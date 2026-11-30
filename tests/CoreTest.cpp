#include <iostream>
#include <LT/Common/Utility/Concurrency/ConcurrentRingBuffer.h>
#include <LT/LyntraNet.h>
#pragma comment(lib,"ws2_32.lib")

using namespace LT;

int main()
{
	LyntraServer server(IOBackendType::IOCP);
	server.AddListener<ProtocolType::TCP>(IPEndPoint(IPAddress::AnyIPv4(), 8000));
	server.Start();
	std::cout << "Server Successfully started\n";

	while (true) Sleep(1);
}