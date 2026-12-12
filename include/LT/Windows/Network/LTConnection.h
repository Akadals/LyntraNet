#ifndef __INCL_LYNTRA_LYNTRANET_CONNECTION_H__
#define __INCL_LYNTRA_LYNTRANET_CONNECTION_H__

#include <LT/Windows/Core/Transport.h>
#include <LT/windows/DefineType.h>

namespace LT
{
	class LTConnection {
	private:
		U_PTR<ITransport> m_transport;
	public:
		explicit LTConnection() {}

		template <ProtocolType TProtocol>
		void NewTransport() {
			m_transport = std::make_unique<Transport<TProtocol>>();
		}
		ITransport* GetTransport() { return m_transport.get(); }
		LTSOCKET GetSock() { return m_transport->Get(); }

		void ShutDown() { m_transport.reset(); }
	};
}

#endif