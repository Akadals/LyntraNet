#ifndef __INCL_LYNTRA_CONNECTION_MANAGER_H__
#define __INCL_LYNTRA_CONNECTION_MANAGER_H__

#include <LT/windows/DefineType.h>
#include <LT/Windows/Network/LTConnection.h>


namespace LT
{
	typedef class ConnectionManager
		CONNMGR, * PCONNCMGR;

	class ConnectionManager
	{
	private:
		//LockFreePool<U_PTR<LTConnection>> m_connectionPool;
		VEC<U_PTR<LTConnection>> m_connections;
	public:
		ConnectionManager() = default;
		template <ProtocolType TProtocol>
		LTConnection* NewConnection()
		{
			auto connection = std::make_unique<LTConnection>(
				std::make_unique<Transport<TProtocol>>());

			auto* result = connection.get();
			m_connections.emplace_back(std::move(connection));
			return result;
		}

		LTConnection* operator[](LTSOCKET _socket)
		{
			for (auto& key : m_connections)
			{
				if (key.get()->GetSock() == _socket)
					return key.get();
			}
			return nullptr;
		}
		LTConnection* operator[](SOCKET _socket)
		{
			for (auto& key : m_connections)
			{
				if (key.get()->GetSock().m_sock == _socket)
					return m_connections[_socket].get();
			}
			return nullptr;
		}
	};
}
#endif