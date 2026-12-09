#include <iostream>
#include <LT/Common/Utility/Concurrency/ConcurrentRingBuffer.h>
#include <LT/LyntraNet.h>
#pragma comment(lib,"ws2_32.lib")

using namespace LT;

int main()
{
	LyntraServer server(IOBackendType::IOCP);
	server.AddListener<ProtocolType::TCP>(IPEndPoint(IPAddress::AnyDualStack(), 8000));
	server.Start();

	while (true) Sleep(1);
}