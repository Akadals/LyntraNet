// SPDX-License-Identifier: MPL-2.0
namespace LT {
    inline DWORD Transport<ProtocolType::TCP>::StartRecv() {
        std::lock_guard lock(m_ioMutex);
        if (m_sendStopped || !m_ownerSock.IsValid())
            return WSAENOTCONN;
        const auto region = m_recvBuffer.AcquireWriteRegion();
        if (region.Empty()) {
            return WSAENOBUFS;
        }

        auto& ctx = m_recvCtx;
        ctx.overlapped = {};

        ctx.wsaBuf[0] = WSABUF{
            static_cast<ULONG>(region.firstSize),
            reinterpret_cast<char*>(region.firstPtr)
        };

        DWORD bufferCount = 1;
        if (region.secondSize != 0) {
            ctx.wsaBuf[1] = WSABUF{
                static_cast<ULONG>(region.secondSize),
                reinterpret_cast<char*>(region.secondPtr)
            };
            bufferCount = 2;
        }

        DWORD flags = 0;
        ctx.pendingOwner = weak_from_this().lock();
        const int result = WSARecv(
            m_ownerSock.m_sock,
            ctx.wsaBuf,
            bufferCount,
            nullptr,
            &flags,
            &ctx.overlapped,
            nullptr);

        if (result == 0) {
            return ERROR_SUCCESS;
        }

        const int error = WSAGetLastError();
        if (error == WSA_IO_PENDING)
            return ERROR_SUCCESS;
        ctx.pendingOwner.reset();
        return static_cast<DWORD>(error);
    }
    inline DWORD Transport<ProtocolType::TCP>::QueueSend(std::string_view bytes) {
        if (bytes.empty())
            return ERROR_SUCCESS;
        std::lock_guard lock(m_ioMutex);
        if (m_sendStopped || !m_ownerSock.IsValid())
            return WSAENOTCONN;

        const auto region = m_sendBuffer.AcquireWriteRegion();
        if (bytes.size() > region.writableSize)
            return WSAENOBUFS;

        const auto first = (std::min)(bytes.size(), region.firstSize);
        if (first != 0)
            std::memcpy(region.firstPtr, bytes.data(), first);
        if (first != bytes.size())
            std::memcpy(region.secondPtr, bytes.data() + first, bytes.size() - first);
        CommitSendBufferWrite(static_cast<DWORD>(bytes.size()));
        return StartSendLocked();
    }

    inline DWORD Transport<ProtocolType::TCP>::StartSend() {
        std::lock_guard lock(m_ioMutex);
        return StartSendLocked();
    }

    inline DWORD Transport<ProtocolType::TCP>::StartSendLocked() {
        if (m_sendStopped || !m_ownerSock.IsValid())
            return WSAENOTCONN;
        if (m_sendPostedBytes != 0)
            return ERROR_SUCCESS;

        const auto region = m_sendBuffer.AcquireReadRegion();
        if (region.Empty())
            return ERROR_SUCCESS;

        auto& ctx = m_sendCtx;
        ctx.overlapped = {};
        DWORD count = 0;
        if (region.firstSize != 0)
            ctx.wsaBuf[count++] = {static_cast<ULONG>(region.firstSize),
                const_cast<char*>(reinterpret_cast<const char*>(region.firstPtr))};
        if (region.secondSize != 0)
            ctx.wsaBuf[count++] = {static_cast<ULONG>(region.secondSize),
                const_cast<char*>(reinterpret_cast<const char*>(region.secondPtr))};

        m_sendPostedBytes = static_cast<DWORD>(region.firstSize + region.secondSize);
        ctx.pendingOwner = weak_from_this().lock();
        const int result = WSASend(m_ownerSock.m_sock, ctx.wsaBuf, count, nullptr, 0,
            &ctx.overlapped, nullptr);
        if (result == 0)
            return ERROR_SUCCESS;
        const int error = WSAGetLastError();
        if (error == WSA_IO_PENDING)
            return ERROR_SUCCESS;
        ctx.pendingOwner.reset();
        m_sendPostedBytes = 0;
        m_sendStopped = true;
        return static_cast<DWORD>(error);
    }

    inline DWORD Transport<ProtocolType::TCP>::CompleteSend(DWORD bytes) {
        std::lock_guard lock(m_ioMutex);
        if (bytes == 0 || bytes > m_sendPostedBytes) {
            m_sendPostedBytes = 0;
            m_sendStopped = true;
            return WSAECONNABORTED;
        }
        CommitSendBufferRead(bytes);
        m_sendPostedBytes = 0;
        return m_sendStopped ? ERROR_SUCCESS : StartSendLocked();
    }

    inline void Transport<ProtocolType::TCP>::Close() {
        std::lock_guard lock(m_ioMutex);
        m_sendStopped = true;
        if (m_ownerSock.IsValid()) {
            closesocket(m_ownerSock.m_sock);
            m_ownerSock = LTSOCKET::INVALID();
        }
    }
}
