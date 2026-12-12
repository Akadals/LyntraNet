#ifndef __INCL_LYNTRA_CONNECTION_MANAGER_H__
#define __INCL_LYNTRA_CONNECTION_MANAGER_H__

#include <LT/windows/DefineType.h>
#include <LT/Windows/Network/LTConnection.h>
#include <LT/Common/Utility/Concurrency/ConcurrentLockFreePool.h>


namespace LT
{
	typedef class ConnectionManager
		CONNMGR, * PCONNCMGR;

	class ConnectionManager
	{
	private:
		LockFreePool<SPSC, LTConnection> m_connectionPool;
		VEC<LTConnection*> m_connections;
	public:
		ConnectionManager() : m_connectionPool(50) {}
		template <ProtocolType TProtocol>
		LTConnection* NewConnection() {
			auto* result = m_connectionPool.Acquire();
			result->NewTransport<TProtocol>();
			m_connections.emplace_back(result);
			return result;
		}

		LTConnection* operator[](LTSOCKET _socket)
		{
			for (auto& key : m_connections)
			{
				if (key->GetSock() == _socket)
					return key;
			}
			return nullptr;
		}
		LTConnection* operator[](SOCKET _socket)
		{
			for (auto& key : m_connections)
			{
				if (key->GetSock().m_sock == _socket)
					return m_connections[_socket];
			}
			return nullptr;
		}
	};
}
#endif