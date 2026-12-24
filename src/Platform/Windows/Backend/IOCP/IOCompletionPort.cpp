// SPDX-License-Identifier: MPL-2.0
#include <LT/Platform/Windows/Backend/IOCP/IOCompletionPort.h>
#include <process.h>

namespace LT {
	IOCompletionPort::IOCompletionPort() :
		IBackend(BackendType::IOCP) {
		GetSystemInfo(&m_sysInfo);
		m_processorSize =
			m_sysInfo.dwNumberOfProcessors *
			THREAD_PER_PROCESSOR;
	}

	LTReturnObject IOCompletionPort::Startup() {
		if (WSAStartup(MAKEWORD(2, 2), &m_wsaData) != 0)
			return {
				RETOBJ_STATE_UNAVAILABLE,
				RETOBJ_WHERE_STARTUP,
				RETOBJ_RSN_STARTUP,
				RETOBJ_ERR_TYPE_OS };

		if ((m_backendHandle = CreateIoCompletionPort(
			INVALID_HANDLE_VALUE,
			NULL, 0, m_processorSize)) == NULL)
			return {
				RETOBJ_STATE_UNAVAILABLE,
				RETOBJ_WHERE_STARTUP,
				RETOBJ_RSN_CICP,
				RETOBJ_ERR_TYPE_OS };

		for (int i = 0; i < m_processorSize; i++)
			_beginthreadex(NULL, 0, ThreadEntry, this, 0, NULL);

		return {
			RETOBJ_STATE_NONE,
			RETOBJ_WHERE_STARTUP };
	}
	void IOCompletionPort::DispatchCompletion(const OVERLAPPED_ENTRY& _entry) {
		if (!_entry.lpOverlapped)
			return;

		auto* ctx = CONTAINING_RECORD(
			_entry.lpOverlapped,
			IOContext,
			overlapped);

		auto pendingOwner = std::move(ctx->pendingOwner);

		const DWORD bytes =
			_entry.dwNumberOfBytesTransferred;

		const LONG status =
			static_cast<LONG>(_entry.lpOverlapped->Internal);

		if (status < 0) [[unlikely]]
		{
			OnIOFailed(ctx, status);
			return;
		}

		switch (ctx->operation)
		{
		case IOOperation::ACCEPT_EX:
		case IOOperation::WSA_ACCEPT:
			OnAcceptCompleted(static_cast<PACPTREQ>(ctx));
			break;
		case IOOperation::RECV:
			OnRecvCompleted(static_cast<PIOCTX>(ctx), bytes);
			break;
		case IOOperation::SEND:
			OnSendCompleted(static_cast<PIOCTX>(ctx), bytes);
			break;

		default:
			break;
		}
	}
	LTReturnObject IOCompletionPort::OnRecvCompleted(PIOCTX _ioCtx, DWORD _byteTrans) {
		auto* transport = _ioCtx->ownerTransport;

		if (_byteTrans == 0) [[unlikely]] {
			OnDisconnected(transport);

			return {
				RETOBJ_STATE_NONE,
				RETOBJ_WHERE_IOCP_WORKER_RECV };
		}

		transport->CommitRecvBufferWrite(_byteTrans);

		const auto received = transport->AcquireRead();

		auto* tcp = dynamic_cast<Transport<ProtocolType::TCP>*>(transport);

		std::string sender = "Unknown";

		if (tcp) {
			const auto* remote = tcp->GetRemoteAddress();

			sender = "[" + remote->GetIPAddress().ToString()
				+ "]:" + std::to_string(remote->Port());
		}

		std::string echo;
		echo.reserve(sender.size() + received.Size() + 16);

		echo.append("[From ");
		echo.append(sender);
		echo.append("] > ");
		echo.append(received.first);
		echo.append(received.second);

		if (echo.back() != '\n')
			echo.push_back('\n');

		std::cout << echo;

		for (const auto& target : m_connectionManager.Snapshot()) {
			const DWORD sendError = target->QueueSend(echo);

			if (sendError == ERROR_SUCCESS)
				continue;

			if (sendError != WSAENOTCONN)
				std::cerr << "Broadcast send failed: " << sendError << '\n';

			OnDisconnected(target.get());
		}

		transport->CommitRecvBufferRead(received.Size());

		const DWORD error = transport->StartRecv();

		if (error != ERROR_SUCCESS) [[unlikely]] {
			WSASetLastError(error);

			LTReturnObject result{
				RETOBJ_STATE_UNAVAILABLE,
				RETOBJ_WHERE_IOCP_WORKER_RECV,
				RETOBJ_RSN_RECV,
				RETOBJ_ERR_TYPE_OS };

			OnDisconnected(transport);
			return result;
		}

		return {
			RETOBJ_STATE_NONE,
			RETOBJ_WHERE_IOCP_WORKER_RECV };
	}
	LTReturnObject IOCompletionPort::OnSendCompleted(PIOCTX _ioCtx, DWORD _byteTrans) {
		auto* transport = _ioCtx->ownerTransport;

		const DWORD error = transport->CompleteSend(_byteTrans);

		if (error != ERROR_SUCCESS) [[unlikely]] {
			WSASetLastError(error);

			LTReturnObject result{
				RETOBJ_STATE_UNAVAILABLE,
				RETOBJ_WHERE_IOCP_WORKER_SEND,
				RETOBJ_RSN_SEND,
				RETOBJ_ERR_TYPE_OS };

			OnDisconnected(transport);
			return result;
		}

		return {
			RETOBJ_STATE_NONE,
			RETOBJ_WHERE_IOCP_WORKER_SEND };
	}
	void IOCompletionPort::OnIOFailed(PIOCTX _context, LONG _status) {
		if (_context->operation == IOOperation::ACCEPT_EX) {
			auto* request = static_cast<PACPTREQ>(_context);
			auto* listener = static_cast<Listener<ProtocolType::TCP>*>(request->ownerListener);
			closesocket(request->acceptSock.m_sock);
			listener->ReleaseAcceptRequest(request);
			listener->PostAccept();
		} else if (_context->operation == IOOperation::SEND || _context->operation == IOOperation::RECV) {
			OnDisconnected(_context->ownerTransport);
		}
	}
	void IOCompletionPort::OnDisconnected(ITransport* _transport) {
		if (!_transport) return;
		_transport->Close();
		m_connectionManager.Remove(_transport);
	}
	LTReturnObject IOCompletionPort::OnAcceptCompleted(PACPTREQ _acptReq) {
		auto transport = std::make_shared<Transport<ProtocolType::TCP>>();

		transport->Set(_acptReq->acceptSock);

		auto listener = dynamic_cast<Listener<ProtocolType::TCP>*>(_acptReq->ownerListener);
		if (!listener) {
			transport->Close();
			return {
				RETOBJ_STATE_NOT_FOUND,
				RETOBJ_WHERE_ON_ACCEPT_COMPLETED,
				RETOBJ_RSN_LISTENER,
				RETOBJ_ERR_TYPE_LT,
				"Listener Not Found" };
		}

		switch (_acptReq->operation) {
		case IOOperation::ACCEPT_EX: {
			const HANDLE port = CreateIoCompletionPort(
				reinterpret_cast<HANDLE>(_acptReq->acceptSock.m_sock),
				m_backendHandle, 0, 0);

			if (port == nullptr) {
				const DWORD error = GetLastError();
				transport->Close();
				listener->ReleaseAcceptRequest(_acptReq);
				listener->PostAccept();
				WSASetLastError(error);
				return {
					RETOBJ_STATE_UNAVAILABLE,
					RETOBJ_WHERE_ON_ACCEPT_COMPLETED,
					RETOBJ_RSN_CICP,
					RETOBJ_ERR_TYPE_OS };
			}

			listener->GetAcceptExSockAddrs(
				_acptReq->buffer,
				transport->GetLocalAddress(),
				transport->GetRemoteAddress());
			listener->ReleaseAcceptRequest(_acptReq);
			listener->PostAccept();
			break;
		}
		case IOOperation::WSA_ACCEPT:
			transport->GetRemoteAddress()->Set(
				reinterpret_cast<sockaddr*>(_acptReq->buffer),
				sizeof(SOCKADDR_STORAGE));
			break;
		}

		if (!m_connectionManager.Register(transport)) {
			transport->Close();
			return { RETOBJ_STATE_UNAVAILABLE, RETOBJ_WHERE_ON_ACCEPT_COMPLETED,
				RETOBJ_RSN_TRANSPORT, RETOBJ_ERR_TYPE_LT, "Connection pool exhausted" };
		}
		const DWORD error = transport->StartRecv();
		if (error != ERROR_SUCCESS) {
			OnDisconnected(transport.get());
			WSASetLastError(error);
			return {
				RETOBJ_STATE_UNAVAILABLE,
				RETOBJ_WHERE_ON_ACCEPT_COMPLETED,
				RETOBJ_RSN_RECV,
				RETOBJ_ERR_TYPE_OS };
		}

		const std::string address =
			"Connected From: " + transport->GetRemoteAddress()->GetIPAddress().ToString() +
			": " + std::to_string(transport->GetRemoteAddress()->Port());
		return {
			RETOBJ_STATE_NONE,
			RETOBJ_WHERE_ON_ACCEPT_COMPLETED ,
			0,0, address.c_str() };
	}
	unsigned WINAPI IOCompletionPort::Worker() { //임시 스레드
		OVERLAPPED_ENTRY entries[MAX_COMPLETION_BATCH];

		while (true) {
			ULONG removed = 0;
			const BOOL res = GQCSEx(
				m_backendHandle,
				entries,
				MAX_COMPLETION_BATCH,
				&removed,
				INFINITE,
				FALSE);

			if (!res) {
				const DWORD error = GetLastError();
				if (error == ERROR_ABANDONED_WAIT_0)
					break;
				//예외처리
				break;
			}
			for (ULONG i = 0; i < removed; i++) {
				DispatchCompletion(entries[i]);
			}
		}
		return NULL;
	}
}