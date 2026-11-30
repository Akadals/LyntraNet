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

	LTReturnObject IOCompletionPort::OnAcceptCompleted(PACPTCTX _acptCtx) {
		auto conn = m_connectionManager.NewConnection<ProtocolType::TCP>();
		auto transport = dynamic_cast<Transport<ProtocolType::TCP>*>(conn->GetTransport());
		if (!transport)
			return {
				RETOBJ_STATE_NOT_FOUND,
				RETOBJ_WHERE_ON_ACCEPT_COMPLETED,
				RETOBJ_RSN_TRANSPORT,
				RETOBJ_ERR_TYPE_LT,
				"Transport Not Found" };

		transport->Set(_acptCtx->m_acceptSock);

		auto listener = dynamic_cast<Listener<ProtocolType::TCP>*>(_acptCtx->m_ownerListener);
		if (!listener)
			return {
				RETOBJ_STATE_NOT_FOUND,
				RETOBJ_WHERE_ON_ACCEPT_COMPLETED,
				RETOBJ_RSN_LISTENER,
				RETOBJ_ERR_TYPE_LT,
				"Listener Not Found" };

		switch (_acptCtx->m_acceptMode) {
		case ACCEPT_EX: {
			if (setsockopt(_acptCtx->m_acceptSock.m_sock, SOL_SOCKET, SO_UPDATE_ACCEPT_CONTEXT,
				(char*)&listener->LTSocket(), sizeof(listener->LTSocket())) == SOCKET_ERROR) {
				closesocket(_acptCtx->m_acceptSock.m_sock);
				return {
					RETOBJ_STATE_UNAVAILABLE,
					RETOBJ_WHERE_ON_ACCEPT_COMPLETED,
					RETOBJ_RSN_SETSOCKOPT,
					RETOBJ_ERR_TYPE_OS };
			}

			const HANDLE port = CreateIoCompletionPort(
				reinterpret_cast<HANDLE>(_acptCtx->m_acceptSock.m_sock),
				m_backendHandle, 0, 0);

			if (port == nullptr) {
				closesocket(_acptCtx->m_acceptSock.m_sock);
				return {
					RETOBJ_STATE_UNAVAILABLE,
					RETOBJ_WHERE_ON_ACCEPT_COMPLETED,
					RETOBJ_RSN_CICP,
					RETOBJ_ERR_TYPE_OS };
			}

			listener->GetAcceptExSockAddrs(
				_acptCtx->m_acceptBuffer,
				transport->GetLocalAddress(),
				transport->GetRemoteAddress());
			listener->PostAccept(transport);

			std::cout << transport->GetRemoteAddress()->GetIPAddress().ToString() <<
				": " << transport->GetRemoteAddress()->Port() << "\n";
			break;
		}
		case WSA_ACCEPT:
			transport->GetLocalAddress()->Set(
				_acptCtx->m_localAddress);
			transport->GetRemoteAddress()->Set(
				_acptCtx->m_remoteAddress);
			break;
		}

		if (transport->StartRecv() != ERROR_SUCCESS)
			return {
				RETOBJ_STATE_UNAVAILABLE,
				RETOBJ_WHERE_ON_ACCEPT_COMPLETED,
				RETOBJ_RSN_RECV,
				RETOBJ_ERR_TYPE_OS };

		_acptCtx->m_contextState.store(CONTEXT_COMPLETED);
		return {
			RETOBJ_STATE_NONE,
			RETOBJ_WHERE_ON_ACCEPT_COMPLETED };
	}
	unsigned WINAPI IOCompletionPort::Worker() { //임시 스레드
		DWORD byteTrans = 0;
		ULONG_PTR completionKey = 0;
		LPOVERLAPPED overlapped = nullptr;
		DWORD64 sessionID = 0;
		BOOL res = FALSE;

		while (true)
		{
			byteTrans = 0;
			completionKey = 0;
			overlapped = nullptr;

			res = GQCS(m_backendHandle, &byteTrans, &completionKey, &overlapped, INFINITE);
			DWORD error = res ? ERROR_SUCCESS : GetLastError();

			if (res)
			{
				IContext* context = CONTAINING_RECORD(overlapped, IContext, m_overlapped);
				if (auto* accept = dynamic_cast<ACPTCTX*>(context)) [[unlikely]]
					OnAcceptCompleted(accept);
				else if (auto* io = dynamic_cast<IOCTX*>(context))
				{
					if (res && io->m_ioType == IOTYPE::READING && byteTrans > 0) {
						auto* transport = io->m_ownerTransport;

						transport->CommitRecv(byteTrans);
						const std::string received = transport->ReadAndConsumeRecv();
						if (auto* tcp = dynamic_cast<Transport<ProtocolType::TCP>*>(transport)) {
							const auto* remote = tcp->GetRemoteAddress();

							std::cout << "From " << remote->GetIPAddress().ToString()
								<< ':' << remote->Port() << "> "
								<< received << std::flush;
						}
						transport->StartRecv();
					}

				}
			}

		}
		return 0;
	}
}