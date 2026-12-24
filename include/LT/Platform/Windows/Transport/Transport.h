// SPDX-License-Identifier: MPL-2.0
#ifndef __INCL_LYNTRA_TRANSPORT_H__
#define __INCL_LYNTRA_TRANSPORT_H__

#include <cstring>
#include <memory>
#include <mutex>
#include <string_view>
#include <LT/Platform/Windows/Network/LTSocket.h>
#include <LT/Protocol/TProtocol.h>
#include <LT/Platform/Windows/Network/IPEndPoint.h>
#include <LT/Concurrency/ConcurrentRingBuffer.h>
#include <LT/Platform/Windows/Backend/IOCP/IOContext.h>

namespace LT
{
	class ITransport : public std::enable_shared_from_this<ITransport>
	{
	protected:
		LTSOCKET m_ownerSock;

		RingBuffer<ZeroCopy, 2048> m_recvBuffer;
		RingBuffer<ZeroCopy, 16384> m_sendBuffer;
	public:
		ITransport() :
			m_ownerSock(LTSOCKET::INVALID()) {}
		virtual ~ITransport() = default;

		LTSOCKET Get() const { return m_ownerSock; }
		void Set(LTSOCKET _sock) { m_ownerSock = _sock; }

		virtual DWORD StartRecv() = 0;
		virtual DWORD StartSend() = 0;
		virtual DWORD QueueSend(std::string_view bytes) = 0;
		virtual DWORD CompleteSend(DWORD bytes) = 0;
		virtual void Close() = 0;

		char* RecvPtr() {return nullptr;}
		char* SendPtr() {return nullptr;}

		void CommitRecvBufferWrite(DWORD _bytes)	{ m_recvBuffer.CommitWrite(_bytes); }
		void CommitRecvBufferRead(size_t _size)		{ m_recvBuffer.CommitRead(_size); }

		void CommitSendBufferWrite(DWORD _bytes)	{ m_sendBuffer.CommitWrite(_bytes); }
		void CommitSendBufferRead(size_t _size)		{ m_sendBuffer.CommitRead(_size); }

		ZeroCopyReadView AcquireRead() {
			const auto region = m_recvBuffer.AcquireReadRegion();
			ZeroCopyReadView view{};

			if (region.firstSize != 0) {
				view.first = std::string_view(
					reinterpret_cast<const char*>(region.firstPtr),
					region.firstSize);
			}

			if (region.secondSize != 0) {
				view.second = std::string_view(
					reinterpret_cast<const char*>(region.secondPtr),
					region.secondSize);
			}

			return view;
		}
	};

	template<ProtocolType TProtocol>
	class Transport;

	template<>
	class Transport<ProtocolType::TCP> : public ITransport
	{
	private:
		IOCTX m_recvCtx{};
		IOCTX m_sendCtx{};
		std::mutex m_ioMutex;
		DWORD m_sendPostedBytes = 0;
		bool m_sendStopped = false;
		DWORD StartSendLocked(); //юс╫ц

		IPEndPoint m_localAddress;
		IPEndPoint m_remoteAddress;
	public:
		Transport<ProtocolType::TCP>() :
			m_localAddress{},
			m_remoteAddress{} {
			m_recvCtx.ownerTransport = this;
			m_recvCtx.operation = IOOperation::RECV;
			m_sendCtx.ownerTransport = this;
			m_sendCtx.operation = IOOperation::SEND;
		}

		IPEndPoint GetLocalAddress() const { return m_localAddress; }
		IPEndPoint GetRemoteAddress() const { return m_remoteAddress; }

		IPEndPoint* GetLocalAddress() { return &m_localAddress; }
		IPEndPoint* GetRemoteAddress() { return &m_remoteAddress; }


		DWORD StartRecv() override;
		DWORD StartSend() override;
		DWORD QueueSend(std::string_view bytes) override;
		DWORD CompleteSend(DWORD bytes) override;
		void Close() override;
	};
}

#include <LT/Platform/Windows/Transport/detail/TCPTransport.inl>
#endif