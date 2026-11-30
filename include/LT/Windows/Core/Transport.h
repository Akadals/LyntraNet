#ifndef __INCL_LYNTRA_TRANSPORT_H__
#define __INCL_LYNTRA_TRANSPORT_H__

#include <LT/Windows/Network/Socket/LTSocket.h>
#include <LT/Common/Protocol/TProtocol.h>
#include <LT/Windows/Network/IPEndPoint.h>
#include <LT/Common/Utility/Concurrency/ConcurrentRingBuffer.h>
#include <LT/Windows/Network/IOContext.h>

namespace LT
{
	class ITransport
	{
	protected:
		LTSOCKET m_ownerSock;

		RingBuffer<ZeroCopy, 65536> m_recvBuffer;
		RingBuffer<ZeroCopy, 65536> m_sendBuffer;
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

		void CommitRecv(DWORD bytes) { m_recvBuffer.CommitWrite(bytes); }
		// #include <string>
		std::string ReadAndConsumeRecv()
		{
			const auto region = m_recvBuffer.AcquireReadRegion();

			std::string received;
			received.reserve(region.firstSize + region.secondSize);

			if (region.firstSize != 0) {
				received.append(
					reinterpret_cast<const char*>(region.firstPtr),
					region.firstSize);
			}

			if (region.secondSize != 0) {
				received.append(
					reinterpret_cast<const char*>(region.secondPtr),
					region.secondSize);
			}

			if (!received.empty()) {
				m_recvBuffer.CommitRead(received.size());
			}

			return received;
		}
	};

	template<ProtocolType TProtocol>
	class Transport;

	template<>
	class Transport<ProtocolType::TCP> : public ITransport
	{
	private:
		IOCTX m_ioCtx; //юс╫ц

		IPEndPoint m_localAddress;
		IPEndPoint m_remoteAddress;
	public:
		Transport<ProtocolType::TCP>() : // 8KiB
			m_ioCtx{},
			m_localAddress{},
			m_remoteAddress{} {
			m_ioCtx.m_ownerTransport = this;
		}

		IPEndPoint GetLocalAddress() const { return m_localAddress; }
		IPEndPoint GetRemoteAddress() const { return m_remoteAddress; }

		IPEndPoint* GetLocalAddress() { return &m_localAddress; }
		IPEndPoint* GetRemoteAddress() { return &m_remoteAddress; }


		DWORD StartRecv() override;
		DWORD StartSend() override;
	};
}

#include <LT/Windows/Core/Implement/Transport/TCPTransport.inl>
#endif