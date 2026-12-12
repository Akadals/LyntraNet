#ifndef __INCL_IO_COMPLETION_PORT_H__
#define __INCL_IO_COMPLETION_PORT_H__

#include <LT/Common/IO/IBackendType.h>
#include <LT/Windows/Network/ConnectionManager.h>
#include <LT/Windows/Core/Listener.h>
#include <LT/Windows/Network/IOContext.h>
#include <LT/Common/Utility/LTReturnObject.h>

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