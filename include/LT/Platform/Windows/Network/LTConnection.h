// SPDX-License-Identifier: MPL-2.0
#ifndef __INCL_LYNTRA_LYNTRANET_CONNECTION_H__
#define __INCL_LYNTRA_LYNTRANET_CONNECTION_H__

#include <LT/Platform/Windows/Transport/Transport.h>
#include <LT/Core/DefineType.h>

namespace LT
{
	class LTConnection {
	private:
		std::shared_ptr<ITransport> m_transport;
	public:
		explicit LTConnection() {}

		void SetTransport(std::shared_ptr<ITransport> transport) {
			m_transport = std::move(transport);
		}
		std::shared_ptr<ITransport> ShareTransport() const { return m_transport; }
		ITransport* GetTransport() { return m_transport.get(); }
		LTSOCKET GetSock() { return m_transport->Get(); }

		void ShutDown() { m_transport.reset(); }
	};
}

#endif
