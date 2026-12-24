// SPDX-License-Identifier: MPL-2.0
#ifndef __INCL_LYNTRA_IOCONTEXT_H__
#define __INCL_LYNTRA_IOCONTEXT_H__

#include <winsock2.h>
#include <atomic>
#include <memory>
#include <LT/Platform/Windows/Network/LTSocket.h>

namespace LT
{
	enum class IOOperation : uint8_t {
		NONE,
		ACCEPT_EX, WSA_ACCEPT,
		RECV, SEND,
		CONNECT, DISCONNECT
	};

	enum class ContextState
	{
		CONTEXT_AVAILABLE,
		CONTEXT_PENDING,
		CONTEXT_COMPLETED,
		CONTEXT_PROCESSING
	};

	class IListener;
	class ITransport;

	typedef struct alignas(64) IOContext 
	{	
		OVERLAPPED					overlapped{};
		std::atomic<ContextState>	state{ ContextState::CONTEXT_AVAILABLE };
		IOOperation					operation{ IOOperation::NONE };
		WSABUF						wsaBuf[2]{};
		ITransport*					ownerTransport	{ nullptr };
		// Transferred to the dispatching worker before this context can be reposted.
		std::shared_ptr<ITransport> pendingOwner;
	} IOCTX, *PIOCTX;

	typedef struct alignas(64) AcceptRequest : public IOContext {
		LTSOCKET	acceptSock{ LTSOCKET::INVALID() };
		IListener* ownerListener{ nullptr };
		char		buffer[2 * (sizeof(SOCKADDR_STORAGE) + 16)]{};
	} ACPTREQ, * PACPTREQ;
}
#endif
