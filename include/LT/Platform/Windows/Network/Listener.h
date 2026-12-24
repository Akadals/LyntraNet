// SPDX-License-Identifier: MPL-2.0
#ifndef __INCL_LYNTRA_LISTENER_H__
#define __INCL_LYNTRA_LISTENER_H__

#include <WinSock2.h>
#include <Windows.h>
#include <MSWSock.h>
#include <ws2tcpip.h>
#include <iostream>
#include <memory>
#include <vector>
#include <atomic>
#include <sal.h>

#include <LT/Core/DefineType.h>
#include <LT/Platform/Windows/Backend/IBackend.h>
#include <LT/Platform/Windows/Network/ConnectionManager.h>
#include <LT/Platform/Windows/Backend/IOCP/IOContext.h>
#include <LT/Platform/Windows/Network/IPEndPoint.h>
#include <LT/Protocol/TProtocol.h>
#include <LT/Platform/Windows/Core/LTReturnObject.h>
#include <LT/Concurrency/ConcurrentLockFreePool.h>
#include <LT/Security/Security.h>
#include <LT/Platform/Windows/Network/LTSocket.h>
#include <LT/Network/ListenerConfig.h>

namespace LT
{
	typedef enum ListenerState
	{
		LSTNR_CREATED,
		LSTNR_BINDING,
		LSTNR_BOUND,
		LSTNR_LISTENING,
		LSTNR_CLOSING,
		LSTNR_CLOSED
	} LSTNRSTATE;

	class IListener {
	protected:
		LTSOCKET		m_listenSock;
		IPEndPoint		m_localEndpoint;
		ProtocolType	m_protocol;

		IBackend*		m_backend;

		LSTNRSTATE		m_state;
	public:
		IListener(
			_In_		ProtocolType		_protocol,
			_In_		const IPEndPoint&	_endpoint) :
			m_protocol		(_protocol),
			m_localEndpoint	(_endpoint),
			m_listenSock	(LTSOCKET::INVALID()),
			m_state			(LSTNR_CREATED),
			m_backend		(nullptr) {}

		virtual ~IListener() { m_backend = nullptr; }

		IListener operator=(const IListener&)	= delete;
		IListener operator=(IListener&&)		= delete;

		virtual LTReturnObject Bind()	{ return {}; }
		virtual LTReturnObject Listen()	{ return {}; }
		virtual LTReturnObject Close()	{ return {}; }

		ProtocolType		Protocol()		const noexcept	{ return m_protocol; }
		LTSOCKET			LTSocket()		const noexcept	{ return m_listenSock; }
		const LTSOCKET&		LTSocket()		noexcept		{ return m_listenSock; }
		SOCKET				Socket()		const noexcept	{ return m_listenSock.m_sock; }
		const SOCKET&		Socket()		noexcept		{ return m_listenSock.m_sock; }
		HANDLE				SocketHandle()	const noexcept	{ return reinterpret_cast<HANDLE>(m_listenSock.m_sock); }
		LSTNRSTATE			State()			const noexcept	{ return m_state; }
		const IPEndPoint&	LocalEndPoint() const noexcept	{ return m_localEndpoint; }

		void				SetBackend(IBackend* _backend) { m_backend = _backend; }
	};

	template<ProtocolType TProtocol>
	class Listener;

	template<>
	class Listener<ProtocolType::TCP> : public IListener {
	private:
		static constexpr int ACPT_CTX_SIZE = 500;
	private:
		LPFN_ACCEPTEX										m_lpAcceptEx;
		LPFN_GETACCEPTEXSOCKADDRS							m_lpGetAcceptExSockaddrs;
		UINT												m_backlog;

		UINT												m_acceptContextSize;
		LockFreePool<SPSC, ACPTREQ, ACPT_CTX_SIZE>			m_acceptContextPool;

		BOOL												m_isUseTLS;
	public:
		explicit Listener<ProtocolType::TCP>(
			_In_		const IPEndPoint&	_endpoint,
			_In_opt_	UINT				_backlog			= SOMAXCONN,
			_In_opt_	UINT				_acceptContextSize	= ACPT_CTX_SIZE) :
			IListener				(ProtocolType::TCP, _endpoint),
			m_backlog				(_backlog),
			m_acceptContextSize		(_acceptContextSize),
			m_lpAcceptEx			(nullptr),
			m_lpGetAcceptExSockaddrs(nullptr),
			m_isUseTLS(FALSE) {}

		LTReturnObject Bind()	override;
		LTReturnObject Listen()	override;
		LTReturnObject Close()	override;

		LTReturnValue<BOOL>		PostAccept();
		LTReturnValue<BOOL>		ReserveAccept();
		LTReturnValue<LTSOCKET> Accept();

		void ReleaseAcceptRequest(PACPTREQ _acptReq) 
		{ m_acceptContextPool.Release(_acptReq); }

		LTReturnObject GetAcceptExSockAddrs(
			_In_  char*			_addrBuffer,
			_Out_ IPEndPoint*	_localAdrPtr,
			_Out_ IPEndPoint*	_remoteAdrPtr);
	private:
		LTReturnValue<BOOL> load_accept_extensions();
	};

	template<>
	class Listener<ProtocolType::UDP> : public IListener {
	public:
		explicit Listener<ProtocolType::UDP>(
			_In_		const IPEndPoint& _endpoint) :
			IListener(ProtocolType::UDP, _endpoint) {}

		LTReturnObject Bind()	override;
		LTReturnObject Close()	override;
	};
	template<>
	class Listener<ProtocolType::QUIC> : public IListener
	{
	public:
		explicit Listener<ProtocolType::QUIC>(
			_In_		const IPEndPoint& _endpoint) :
			IListener(ProtocolType::QUIC, _endpoint) {}
		LTReturnObject Bind()	override { return{}; }
		LTReturnObject Close()	override { return{}; }
	};
	template<>
	class Listener<ProtocolType::KCP> : public IListener
	{
	public:
		explicit Listener<ProtocolType::KCP>(
			_In_		const IPEndPoint& _endpoint) :
			IListener(ProtocolType::KCP, _endpoint) {}
		LTReturnObject Bind()	override { return{}; }
		LTReturnObject Close()	override { return{}; }
	};
	template<>
	class Listener<ProtocolType::RTP> : public IListener
	{
	public:
		explicit Listener<ProtocolType::RTP>(
			_In_		const IPEndPoint& _endpoint) :
			IListener(ProtocolType::RTP, _endpoint) {}
		LTReturnObject Bind()	override { return{}; }
		LTReturnObject Close()	override { return{}; }
	};
}

#include <LT/Platform/Windows/Network/detail/TCPListener.inl>
#include <LT/Platform/Windows/Network/detail/UDPListener.inl>
#include <LT/Platform/Windows/Network/detail/QUICListener.inl>
#include <LT/Platform/Windows/Network/detail/KCPListener.inl>
#endif //__INCL_LYNTRA_LISTENER_H__