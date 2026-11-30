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
		static const int THREAD_PER_PROCESSOR = 4;
	private:
		WSADATA m_wsaData;
		SYSTEM_INFO m_sysInfo;
		DWORD m_processorSize;
	public:
		IOCompletionPort();
		LTReturnObject Startup() override;
	private:
		LTReturnObject OnAcceptCompleted(PACPTCTX _acptCtx);
		
		static unsigned WINAPI ThreadEntry(void* _this)
		{ return static_cast<IOCompletionPort*>(_this)->Worker(); }
		unsigned WINAPI Worker();
	};
}

#endif //__INCL_IO_COMPLETION_PORT_H__