#include <LT/Windows/Core/IOCompletionPort.h>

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
	void IOCompletionPort::DispatchCompletion(const OVERLAPPED_ENTRY& entry) {
		if (!entry.lpOverlapped)
			return;

		auto* ctx = CONTAINING_RECORD(
			entry.lpOverlapped,
			IOContext,
			overlapped);

		const DWORD bytes =
			entry.dwNumberOfBytesTransferred;

		const LONG status =
			static_cast<LONG>(entry.lpOverlapped->Internal);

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
			OnRecvCompleted(
				static_cast<PIOCTX>(ctx), bytes);
			break;

		case IOOperation::SEND:
			OnSendCompleted(
				static_cast<PIOCTX>(ctx), bytes);
			break;

		default:
			break;
		}
	}
	LTReturnObject IOCompletionPort::OnRecvCompleted(PIOCTX ioCtx, DWORD byteTrans)
	{
		return LTReturnObject();
	}
	LTReturnObject IOCompletionPort::OnSendCompleted(PIOCTX ioCtx, DWORD byteTrans)
	{
		return LTReturnObject();
	}
	void IOCompletionPort::OnIOFailed(PIOCTX context, LONG status)
	{}
	void IOCompletionPort::OnDisconnected(ITransport* transport)
	{}
	LTReturnObject IOCompletionPort::OnAcceptCompleted(PACPTREQ _acptReq) {
		auto conn = m_connectionManager.NewConnection<ProtocolType::TCP>();
		auto transport = dynamic_cast<Transport<ProtocolType::TCP>*>(conn->GetTransport());
		if (!transport)
			return {
				RETOBJ_STATE_NOT_FOUND,
				RETOBJ_WHERE_ON_ACCEPT_COMPLETED,
				RETOBJ_RSN_TRANSPORT,
				RETOBJ_ERR_TYPE_LT,
				"Transport Not Found" };

		transport->Set(_acptReq->acceptSock);

		auto listener = dynamic_cast<Listener<ProtocolType::TCP>*>(_acptReq->ownerListener);
		if (!listener)
			return {
				RETOBJ_STATE_NOT_FOUND,
				RETOBJ_WHERE_ON_ACCEPT_COMPLETED,
				RETOBJ_RSN_LISTENER,
				RETOBJ_ERR_TYPE_LT,
				"Listener Not Found" };

		switch (_acptReq->operation) {
		case IOOperation::ACCEPT_EX: {
			const HANDLE port = CreateIoCompletionPort(
				reinterpret_cast<HANDLE>(_acptReq->acceptSock.m_sock),
				m_backendHandle, 0, 0);

			if (port == nullptr) {
				closesocket(_acptReq->acceptSock.m_sock);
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

		if (transport->StartRecv() != ERROR_SUCCESS)
			return {
				RETOBJ_STATE_UNAVAILABLE,
				RETOBJ_WHERE_ON_ACCEPT_COMPLETED,
				RETOBJ_RSN_RECV,
				RETOBJ_ERR_TYPE_OS };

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