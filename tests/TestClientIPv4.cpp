#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <winsock2.h>
#include <ws2tcpip.h>
#include "TestEchoConsole.h"

#pragma comment(lib, "Ws2_32.lib")

int main(int argc, char* argv[])
{
    constexpr unsigned short serverPort = 8000;
    const bool loopback = argc > 1 && std::string_view(argv[1]) == "--loopback";
    const char* serverAddress = loopback ? "127.0.0.1" : "172.30.1.60";
    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(serverPort);

    WSADATA data{};
    const int error = WSAStartup(MAKEWORD(2, 2), &data);
    if (error != 0)
    {
        std::cerr << "WSAStartup failed: " << error << '\n';
        return 1;
    }

    const SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET)
    {
        std::cerr << "socket failed: " << WSAGetLastError() << '\n';
        WSACleanup();
        return 1;
    }

    int result = 1;
    if (InetPtonA(AF_INET, serverAddress, &server.sin_addr) != 1)
        std::cerr << "Invalid server IPv4 address.\n";
    else if (connect(sock, reinterpret_cast<const sockaddr*>(&server), sizeof(server)) == SOCKET_ERROR)
        std::cerr << "connect failed: " << WSAGetLastError() << '\n';
    else
    {
        std::cout << "Connected to " << serverAddress << ":" << serverPort << '\n';
        result = RunChatConsole(sock);
    }

    closesocket(sock);
    WSACleanup();
    return result;
}
