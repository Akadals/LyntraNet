namespace LT {
    inline DWORD Transport<ProtocolType::TCP>::StartRecv()
    {
        const auto region = m_recvBuffer.AcquireWriteRegion();
        if (region.Empty()) {
            return WSAENOBUFS;
        }

        auto& ctx = m_ioCtx;
        ctx.m_overlapped = {};
        ctx.m_ownerTransport = this;
        ctx.m_ioType = IOTYPE::READING;

        ctx.m_wsaBuf[0] = WSABUF{
            static_cast<ULONG>(region.firstSize),
            reinterpret_cast<char*>(region.firstPtr)
        };

        DWORD bufferCount = 1;
        if (region.secondSize != 0) {
            ctx.m_wsaBuf[1] = WSABUF{
                static_cast<ULONG>(region.secondSize),
                reinterpret_cast<char*>(region.secondPtr)
            };
            bufferCount = 2;
        }

        DWORD flags = 0;
        const int result = WSARecv(
            m_ownerSock.m_sock,
            ctx.m_wsaBuf,
            bufferCount,
            nullptr,
            &flags,
            &ctx.m_overlapped,
            nullptr);

        if (result == 0) {
            return ERROR_SUCCESS;
        }

        const int error = WSAGetLastError();
        return error == WSA_IO_PENDING ? ERROR_SUCCESS : static_cast<DWORD>(error);
    }
	inline DWORD Transport<ProtocolType::TCP>::StartSend()
	{
		return 0;
	}
}