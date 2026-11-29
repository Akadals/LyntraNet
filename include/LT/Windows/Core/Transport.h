#ifndef __INCL_LYNTRA_TRANSPORT_H__
#define __INCL_LYNTRA_TRANSPORT_H__

#include <LT/Windows/Network/Socket/LTSocket.h>
#include <LT/Common/Protocol/TProtocol.h>
#include <LT/Windows/Network/IPEndPoint.h>
#include <LT/Common/Utility/Concurrency/ConcurrentRingBuffer.h>

namespace LT
{
	class ITransport
	{
	protected:
		LTSOCKET m_ownerSock;

		RingBuffer<ZeroCopy,65536> m_recvBuffer{};
		RingBuffer<ZeroCopy,65536> m_sendBuffer{};
	public:
		ITransport() :
			m_ownerSock(LTSOCKET::INVALID()) {}
		virtual ~ITransport() = default;

		LTSOCKET Get() const { return m_ownerSock; }
		void Set(LTSOCKET _sock) { m_ownerSock = _sock; }

		virtual DWORD StartRecv() = 0;
		virtual DWORD StartSend() = 0;

		char* RecvPtr() {return nullptr;}
		char* SendPtr() {return nullptr;}
	};

	template<ProtocolType TProtocol>
	class Transport;

	template<>
	class Transport<ProtocolType::TCP> : public ITransport
	{
	private:
		IPEndPoint m_localAddress;
		IPEndPoint m_remoteAddress;
	public:
		Transport<ProtocolType::TCP>() : // 8KiB
			m_localAddress{},
			m_remoteAddress{} {}

		IPEndPoint GetLocalAddress() const { return m_localAddress; }
		IPEndPoint GetRemoteAddress() const { return m_remoteAddress; }

		IPEndPoint* GetLocalAddress() { return &m_localAddress; }
		IPEndPoint* GetRemoteAddress() { return &m_remoteAddress; }


		DWORD StartRecv() override { return 0; }
		DWORD StartSend() override { return 0; }
	};
}
#endif