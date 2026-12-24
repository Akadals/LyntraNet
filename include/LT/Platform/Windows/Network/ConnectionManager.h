// SPDX-License-Identifier: MPL-2.0
#ifndef __INCL_LYNTRA_CONNECTION_MANAGER_H__
#define __INCL_LYNTRA_CONNECTION_MANAGER_H__

#include <memory>
#include <mutex>
#include <vector>
#include <LT/Core/DefineType.h>
#include <LT/Platform/Windows/Network/LTConnection.h>
#include <LT/Concurrency/ConcurrentLockFreePool.h>


namespace LT
{
	typedef class ConnectionManager
		CONNMGR, * PCONNCMGR;

	class ConnectionManager
	{
	private:
		mutable std::mutex m_mutex;
		LockFreePool<SPSC, LTConnection> m_connectionPool;
		VEC<LTConnection*> m_connections;
	public:
		ConnectionManager() : m_connectionPool(50) {}
		bool Register(const std::shared_ptr<ITransport>& transport) {
			std::lock_guard lock(m_mutex);
			auto* conn = m_connectionPool.Acquire();
			if (!conn) return false;
			conn->SetTransport(transport);
			m_connections.emplace_back(conn);
			return true;
		}

		void Remove(ITransport* transport) {
			std::lock_guard lock(m_mutex);
			for (auto& conn : m_connections) {
				if (conn->GetTransport() != transport) continue;
				conn->ShutDown();
				m_connectionPool.Release(conn);
				conn = m_connections.back();
				m_connections.pop_back();
				return;
			}
		}

		std::vector<std::shared_ptr<ITransport>> Snapshot() const {
			std::lock_guard lock(m_mutex);
			std::vector<std::shared_ptr<ITransport>> targets;
			targets.reserve(m_connections.size());
			for (const auto* conn : m_connections)
				targets.push_back(conn->ShareTransport());
			return targets;
		}

		size_t ConnectionCount() const {
			std::lock_guard lock(m_mutex);
			return m_connections.size();
		}
	};
}
#endif
