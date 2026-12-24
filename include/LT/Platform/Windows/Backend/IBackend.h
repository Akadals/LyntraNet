// SPDX-License-Identifier: MPL-2.0
#ifndef __INCL_LYNTRA_INTERFACE_BACKEND_TYPE_H__
#define __INCL_LYNTRA_INTERFACE_BACKEND_TYPE_H__

#include <LT/Backend/BackendType.h>
#include <LT/Platform/Windows/Core/LTReturnObject.h>
#include <LT/Platform/Windows/Network/ConnectionManager.h>

namespace LT
{
	class IBackend {
	protected:
		CONNMGR m_connectionManager;
		BackendType m_backendType;
		HANDLE m_backendHandle;
	public:
		IBackend(BackendType _backendType) :
			m_connectionManager(),
			m_backendType(_backendType) {}
		virtual ~IBackend() = default;
		virtual LTReturnObject Startup() = 0;

		HANDLE Handle() const { return m_backendHandle; }
	};
}

#endif