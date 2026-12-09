namespace LT {
    inline LTReturnObject Listener<ProtocolType::TCP>::Bind() {
        m_state = LSTNR_BINDING;

        if ((m_listenSock.m_sock = WSASocket(
            m_localEndpoint.Family(),
            SOCK_STREAM,
            IPPROTO_TCP,
            NULL,
            SG_UNCONSTRAINED_GROUP,
            WSA_FLAG_OVERLAPPED)) == INVALID_SOCKET)
            return { 
                RETOBJ_STATE_UNAVAILABLE, 
                RETOBJ_WHERE_WSASOCKET,
                RETOBJ_RSN_SOCK, 
                RETOBJ_ERR_TYPE_OS };

        if (m_localEndpoint.GetIPAddress().IsDualStack()) {
            DWORD ipv6Only = 0;
            if ((setsockopt(
                m_listenSock.m_sock,
                IPPROTO_IPV6,
                IPV6_V6ONLY,
                reinterpret_cast<const char*>(&ipv6Only),
                sizeof(ipv6Only))) == SOCKET_ERROR)
                    std::cout << "setsockopt Error: "
                    << WSAGetLastError() << '\n';
        }

        if (::bind(
            m_listenSock.m_sock,
            m_localEndpoint.Data(),
            *m_localEndpoint.Length()) == SOCKET_ERROR) {
            if (closesocket(m_listenSock.m_sock) == SOCKET_ERROR)
                return { 
                RETOBJ_STATE_UNAVAILABLE,
                RETOBJ_WHERE_BIND,
                RETOBJ_RSN_SOCK,
                RETOBJ_ERR_TYPE_OS };

            return {
                RETOBJ_STATE_INVALID_ARGUMENT,
                RETOBJ_WHERE_BIND,
                RETOBJ_RSN_BIND,
                RETOBJ_ERR_TYPE_OS };
        }

        if (m_localEndpoint.Port() == 0) {
            SOCKADDR_STORAGE boundAddress{};
            int nameLen = sizeof(boundAddress);
            auto* name = reinterpret_cast<sockaddr*>(&boundAddress);

            if (::getsockname(m_listenSock.m_sock, name, &nameLen) == SOCKET_ERROR) {
                if (closesocket(m_listenSock.m_sock) == SOCKET_ERROR)
                    return {
                        RETOBJ_STATE_UNAVAILABLE,
                        RETOBJ_WHERE_BIND,
                        RETOBJ_RSN_SOCK,
                        RETOBJ_ERR_TYPE_OS };
                return {
                    RETOBJ_STATE_UNAVAILABLE,
                    RETOBJ_WHERE_BIND,
                    RETOBJ_RSN_GETSOCKNAME,
                    RETOBJ_ERR_TYPE_OS };
            }
            else m_localEndpoint.Set(name, nameLen);
        }

        // IOCP가 아닌경우 수정
        if (CICP(
            SocketHandle(),
            m_backend->Handle(),
            reinterpret_cast<ULONG_PTR>(this),
            0) == NULL) {
            closesocket(m_listenSock.m_sock);
            m_listenSock.m_sock = INVALID_SOCKET;

            return {
                RETOBJ_STATE_UNAVAILABLE,
                RETOBJ_WHERE_BIND,
                RETOBJ_RSN_CICP,
                RETOBJ_ERR_TYPE_OS };
        }
        m_state = LSTNR_BOUND;

        return {
            RETOBJ_STATE_NONE,
            RETOBJ_WHERE_BIND };
    }

    inline LTReturnObject Listener<ProtocolType::TCP>::Listen() {
        if (listen(
            m_listenSock.m_sock,
            m_backlog) == SOCKET_ERROR) {
            if (m_listenSock.m_sock != INVALID_SOCKET) {
                closesocket(m_listenSock.m_sock);
                return {
                    RETOBJ_STATE_UNAVAILABLE,
                    RETOBJ_WHERE_LISTEN,
                    RETOBJ_RSN_SOCK,
                    RETOBJ_ERR_TYPE_OS };
            }
            return {
                RETOBJ_STATE_UNAVAILABLE,
                RETOBJ_WHERE_LISTEN,
                RETOBJ_RSN_LISTEN,
                RETOBJ_ERR_TYPE_OS };
        }

        auto res = load_accept_extensions();

        if (!res.Value())
            return res;

        m_state = LSTNR_LISTENING;

        const std::string str = "Listening on port " + std::to_string(m_localEndpoint.Port());
        return {
            RETOBJ_STATE_NONE,
            RETOBJ_WHERE_LISTEN,
            0,0, str.c_str() };
    }

    inline LTReturnObject Listener<ProtocolType::TCP>::Close() {
        if (m_listenSock.m_sock == INVALID_SOCKET)
            return {
                RETOBJ_STATE_UNAVAILABLE,
                RETOBJ_WHERE_CLOSE,
                RETOBJ_RSN_SOCK,
                RETOBJ_ERR_TYPE_OS };

        m_state = LSTNR_CLOSING;

        for (auto& ctx : m_pendingAcceptContexts)
            CancelIoEx(SocketHandle(), &ctx->m_overlapped);

        if (closesocket(m_listenSock.m_sock) == SOCKET_ERROR)
            return {
                RETOBJ_STATE_UNAVAILABLE,
                RETOBJ_WHERE_CLOSE,
                RETOBJ_RSN_SOCK,
                RETOBJ_ERR_TYPE_OS };

        m_listenSock.m_sock = INVALID_SOCKET;
        m_state = LSTNR_CLOSED;

        return {
            RETOBJ_STATE_NONE,
            RETOBJ_WHERE_CLOSE };
    }

    inline LTReturnValue<BOOL> Listener<ProtocolType::TCP>::PostAccept(ITransport* _transport) {
        if (m_state != LSTNR_LISTENING)
            return {
                RETOBJ_STATE_CONFLICT,
                RETOBJ_WHERE_POSTACCEPT,
                RETOBJ_RSN_LISTEN,
                RETOBJ_ERR_TYPE_LT,
                "This Listner Is Not Listening | Handle: N/A",
                FALSE };

        auto remoteCtx = new ACPTCTX(); //m_acceptContextPool.Acquire();
        remoteCtx->m_contextState.store(CONTEXT_AVAILABLE);

        if ((remoteCtx->m_acceptSock.m_sock = WSASocket(
            m_localEndpoint.Family(),
            SOCK_STREAM,
            IPPROTO_TCP,
            NULL,
            SG_UNCONSTRAINED_GROUP,
            WSA_FLAG_OVERLAPPED)) == INVALID_SOCKET) {
            if (remoteCtx->m_acceptSock.m_sock != INVALID_SOCKET)
                closesocket(remoteCtx->m_acceptSock.m_sock);

            m_acceptContextPool.Release(std::move(remoteCtx));
            remoteCtx = nullptr;

            return {
                RETOBJ_STATE_UNAVAILABLE,
                RETOBJ_WHERE_POSTACCEPT,
                RETOBJ_RSN_SOCK,
                RETOBJ_ERR_TYPE_OS,
                "", FALSE};
        }

        DWORD bytes = 0;
        DWORD dwLen = sizeof(SOCKADDR_STORAGE) + 16;

        if (!m_lpAcceptEx(
            m_listenSock.m_sock,
            remoteCtx->m_acceptSock.m_sock,
            remoteCtx->m_acceptBuffer,
            0,
            dwLen,
            dwLen,
            &bytes,
            &remoteCtx->m_overlapped)) {
            const DWORD error = WSAGetLastError();

            if (error != WSA_IO_PENDING) {
                if (remoteCtx->m_acceptSock.m_sock != INVALID_SOCKET)
                    closesocket(remoteCtx->m_acceptSock.m_sock);

                m_acceptContextPool.Release(std::move(remoteCtx));
                remoteCtx = nullptr;

                return {
                    RETOBJ_STATE_UNAVAILABLE,
                    RETOBJ_WHERE_POSTACCEPT,
                    RETOBJ_RSN_ACPTEX,
                    RETOBJ_ERR_TYPE_OS,
                    "", FALSE };
            }
        }
        remoteCtx->m_acceptMode = ACCEPT_EX;
        remoteCtx->m_contextState.store(CONTEXT_PENDING);
        remoteCtx->m_ownerListener = this;

        m_pendingAcceptContexts.emplace_back(std::move(remoteCtx));
        remoteCtx = nullptr;
        return {
            RETOBJ_STATE_PENDING,
            RETOBJ_WHERE_POSTACCEPT,
            0, 0, "", TRUE };
    }

    inline LTReturnValue<BOOL> Listener<ProtocolType::TCP>::ReserveAccept(ITransport* _transport) {
        int falseCount = 0;
        for (int i = 0; i < m_acceptContextSize; i++) {
            if (PostAccept(_transport).Value() == FALSE)
                falseCount++;
        }
        if (falseCount == m_acceptContextSize)
            return {
                RETOBJ_STATE_UNAVAILABLE,
                RETOBJ_WHERE_RESERVEACCEPT,
                RETOBJ_RSN_ACPTEX,
                RETOBJ_ERR_TYPE_OS,
                "",FALSE };
        return {
            RETOBJ_STATE_NONE,
            RETOBJ_WHERE_RESERVEACCEPT,
            0, 0, "", TRUE };
    }

    inline LTReturnValue<LTSOCKET> Listener<ProtocolType::TCP>::Accept() {
        if (m_state != LSTNR_LISTENING)
            return {
                RETOBJ_STATE_CONFLICT,
                RETOBJ_WHERE_POSTACCEPT,
                RETOBJ_RSN_LISTEN,
                RETOBJ_ERR_TYPE_LT,
                "This Listner Is Not Listening | Handle: N/A",
                FALSE };

        auto remoteCtx = new ACPTCTX(); //m_acceptContextPool.Acquire();
        remoteCtx->m_contextState.store(CONTEXT_AVAILABLE);

        remoteCtx->m_localAddress.Set(m_localEndpoint);

        if ((remoteCtx->m_acceptSock.m_sock = WSAAccept(
            m_listenSock.m_sock,
            remoteCtx->m_remoteAddress.Data(),
            remoteCtx->m_remoteAddress.Length(),
            NULL,
            NULL)) == INVALID_SOCKET) {
            m_acceptContextPool.Release(std::move(remoteCtx));
            remoteCtx = nullptr;

            return {
            RETOBJ_STATE_UNAVAILABLE,
            RETOBJ_WHERE_ACCEPT,
            RETOBJ_RSN_SOCK,
            RETOBJ_ERR_TYPE_OS,
            "", LTSOCKET::INVALID()};
        }

        if (CICP(
            (HANDLE)remoteCtx->m_acceptSock.m_sock,
            m_backend->Handle(),
            (ULONG_PTR)remoteCtx,
            0) == INVALID_HANDLE_VALUE) {
            m_acceptContextPool.Release(std::move(remoteCtx));
            remoteCtx = nullptr;

            return {
                RETOBJ_STATE_UNAVAILABLE,
                RETOBJ_WHERE_ACCEPT,
                RETOBJ_RSN_CICP,
                RETOBJ_ERR_TYPE_OS,
                "", LTSOCKET::INVALID() };
        }


        remoteCtx->m_acceptMode = WSA_ACCEPT;
        remoteCtx->m_contextState.store(CONTEXT_PENDING);
        remoteCtx->m_ownerListener = this;
        m_pendingAcceptContexts.emplace_back(std::move(remoteCtx));
        remoteCtx = nullptr;

        return {
            RETOBJ_STATE_NONE,
            RETOBJ_WHERE_ACCEPT,
            0, 0, "",
            remoteCtx->m_acceptSock };
    }

    inline LTReturnObject Listener<ProtocolType::TCP>::GetAcceptExSockAddrs(
        char*       _addrBuffer,
        IPEndPoint* _localAdrPtr,
        IPEndPoint* _remoteAdrPtr) {
        PSOCKADDR localAdr = nullptr;
        PSOCKADDR remoteAdr = nullptr;
        int localAdrLen = 0;
        int remoteAdrLen = 0;

        DWORD dwLen = sizeof(SOCKADDR_STORAGE) + 16;

        m_lpGetAcceptExSockaddrs(
            _addrBuffer,
            0,
            dwLen,
            dwLen,
            &localAdr,
            &localAdrLen,
            &remoteAdr,
            &remoteAdrLen);
        if (localAdr == nullptr || localAdrLen <= 0 ||
            remoteAdr == nullptr || remoteAdrLen <= 0)
            return {
                RETOBJ_STATE_INVALID_ARGUMENT,
                RETOBJ_WHERE_GETACCEPTEXSOCKADDRS,
                RETOBJ_RSN_ACPTEXSOCKADDRS,
                RETOBJ_ERR_TYPE_OS };

        _localAdrPtr->Set(localAdr, localAdrLen);
        _remoteAdrPtr->Set(remoteAdr, remoteAdrLen);

        return {
            RETOBJ_STATE_NONE,
            RETOBJ_WHERE_GETACCEPTEXSOCKADDRS };
    }

    inline LTReturnValue<BOOL> Listener<ProtocolType::TCP>::load_accept_extensions() {
        if (m_lpAcceptEx && m_lpGetAcceptExSockaddrs) [[unlikely]]
            return {
            RETOBJ_STATE_NONE,
            RETOBJ_WHERE_LOAD_ACCEPT_EXTENSIONS,
            0, 0, "", TRUE };

        DWORD bytes = 0;

        auto load = [&](GUID guid, auto& function) -> bool {
            return WSAIoctl(
                m_listenSock.m_sock,
                SIO_GET_EXTENSION_FUNCTION_POINTER,
                &guid,
                sizeof(guid),
                reinterpret_cast<PVOID*>(&function),
                sizeof(function),
                &bytes,
                nullptr,
                nullptr
            ) != SOCKET_ERROR;
            };

        if (!m_lpAcceptEx && !load(WSAID_ACCEPTEX, m_lpAcceptEx))
            return {
                RETOBJ_STATE_UNAVAILABLE,
                RETOBJ_WHERE_LOAD_ACCEPT_EXTENSIONS,
                RETOBJ_RSN_ACPTEX,
                RETOBJ_ERR_TYPE_OS,
                "", FALSE };

        if (!m_lpGetAcceptExSockaddrs && !load(WSAID_GETACCEPTEXSOCKADDRS, m_lpGetAcceptExSockaddrs))
            return {
                RETOBJ_STATE_UNAVAILABLE,
                RETOBJ_WHERE_LOAD_ACCEPT_EXTENSIONS,
                RETOBJ_RSN_ACPTEXSOCKADDRS,
                RETOBJ_ERR_TYPE_OS,
                "", FALSE };

        return {
            RETOBJ_STATE_NONE,
            RETOBJ_WHERE_LOAD_ACCEPT_EXTENSIONS,
            0, 0, "", TRUE };
    }
}
