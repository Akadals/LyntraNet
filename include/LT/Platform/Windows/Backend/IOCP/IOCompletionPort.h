// SPDX-License-Identifier: MPL-2.0
#ifndef __INCL_IO_COMPLETION_PORT_H__
#define __INCL_IO_COMPLETION_PORT_H__

#include <LT/Platform/Windows/Backend/IBackend.h>
#include <LT/Platform/Windows/Network/ConnectionManager.h>
#include <LT/Platform/Windows/Network/Listener.h>
#include <LT/Platform/Windows/Backend/IOCP/IOContext.h>
#include <LT/Platform/Windows/Core/LTReturnObject.h>

namespace LT
{
	class IOCompletionPort : public IBackend
	{
	private:
		static constexpr DWORD THREAD_PER_PROCESSOR = 4;
		static constexpr ULONG MAX_COMPLETION_BATCH = 32;
	private:
		WSADATA m_wsaData;
		SYSTEM_INFO m_sysInfo;
		DWORD m_processorSize;
	public:
		IOCompletionPort();
		LTReturnObject Startup() override;
	private:
		void DispatchCompletion(const OVERLAPPED_ENTRY&);
		LTReturnObject OnAcceptCompleted(PACPTREQ);
		LTReturnObject OnRecvCompleted(PIOCTX, DWORD);
		LTReturnObject OnSendCompleted(PIOCTX, DWORD);
		void OnIOFailed(PIOCTX, LONG);
		void OnDisconnected(ITransport*);

		static unsigned WINAPI ThreadEntry(void* _this)
		{ return static_cast<IOCompletionPort*>(_this)->Worker(); }
		unsigned WINAPI Worker();
	};
}

#endif //__INCL_IO_COMPLETION_PORT_H__