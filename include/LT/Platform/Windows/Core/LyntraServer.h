// SPDX-License-Identifier: MPL-2.0
#ifndef __INCL_LYNTRA_SERVER_H__
#define __INCL_LYNTRA_SERVER_H__

#include <memory>
#include <vector>
#include <atomic>

#include <LT/Backend/BackendType.h>
#include <LT/Platform/Windows/Backend/IBackend.h>
#include <LT/Platform/Windows/Backend/IOCP/IOCompletionPort.h>
#include <LT/Protocol/TProtocol.h>
#include <LT/Platform/Windows/Network/Listener.h>
#include <LT/Platform/Windows/Core/LTReturnObject.h>

namespace LT
{
	class LyntraServer
	{
	public:
		static const size_t MAX_LISTENER_SIZE = 10;
	private:
		IOBackendType m_ioBackendType;
		U_PTR<IBackend> m_backend;

		std::vector<U_PTR<IListener>> m_listeners;
		std::atomic<bool> m_isRunning = false;
	public:
		LyntraServer() = default;
		LyntraServer(IOBackendType _backendType) :
			m_ioBackendType(_backendType)
		{
			switch (m_ioBackendType) {
			case IOBackendType::IOCP:
				m_backend = std::make_unique<IOCompletionPort>();
				break;
			case IOBackendType::EPOLL: break;
			case IOBackendType::IO_URING: break;
			case IOBackendType::KQUEUE: break;
			}
		}

		LTReturnObject Start();
		LTReturnObject Stop() { return{}; };
		void Wait() {};

		template<ProtocolType TProtocol>
		LTReturnObject AddListener(
			_In_ const IPEndPoint& _endpoint);

		template<ProtocolType TProtocol>
		LTReturnObject AddListener(
			_In_ const IPAddress& _address,
			_In_ UINT16 _port);
	};
}

#endif