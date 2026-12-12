#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <winsock2.h>
#include <ws2tcpip.h>

#include <algorithm>
#include <climits>
#include <cstddef>
#include <iostream>
#include <string>
#include <string_view>

#ifdef _MSC_VER
#pragma comment(lib, "Ws2_32.lib")
#endif

namespace
{
    constexpr unsigned short ServerPort = 8000;

    bool SendAll(SOCKET sock, std::string_view bytes)
    {
        while (!bytes.empty())
        {
            const int size = static_cast<int>(
                std::min(bytes.size(), static_cast<std::size_t>(INT_MAX)));

            const int sent = send(sock, bytes.data(), size, 0);

            if (sent == SOCKET_ERROR)
            {
                std::cerr << "send failed: " << WSAGetLastError() << '\n';
                return false;
            }

            if (sent == 0)
            {
                std::cerr << "send returned zero bytes.\n";
                return false;
            }

            bytes.remove_prefix(static_cast<std::size_t>(sent));
        }

        return true;
    }

    int RunChat(SOCKET sock)
    {
        constexpr char ServerAddress[] = "fe80::96bd:7933:f54a:60f3";

        sockaddr_in6 server{};
        server.sin6_family = AF_INET6;
        server.sin6_port = htons(ServerPort);
        server.sin6_scope_id = 10;

        if (InetPtonA(AF_INET6, ServerAddress, &server.sin6_addr) != 1)
        {
            std::cerr << "Invalid server IPv6 address.\n";
            return 1;
        }

        if (connect(sock, reinterpret_cast<const sockaddr*>(&server),
            sizeof(server)) == SOCKET_ERROR)
        {
            std::cerr << "connect failed: " << WSAGetLastError() << '\n';
            return 1;
        }

        std::cout << "Connected to [" << ServerAddress << "]: " << ServerPort << '\n'
            << "Type a message or /quit to exit.\n";

        std::string message;

        while (true)
        {
            std::cout << "> ";

            if (!std::getline(std::cin, message) || message == "/quit")
                break;

            if (message.empty())
                continue;

            message.push_back('\n');

            if (!SendAll(sock, message))
                return 1;
        }

        shutdown(sock, SD_SEND);
        return 0;
    }
}

int main()
{
    WSADATA data{};
    const int error = WSAStartup(MAKEWORD(2, 2), &data);

    if (error != 0)
    {
        std::cerr << "WSAStartup failed: " << error << '\n';
        return 1;
    }

    const SOCKET sock = socket(AF_INET6, SOCK_STREAM, IPPROTO_TCP);

    if (sock == INVALID_SOCKET)
    {
        std::cerr << "socket failed: " << WSAGetLastError() << '\n';
        WSACleanup();
        return 1;
    }

    const int result = RunChat(sock);

    closesocket(sock);
    WSACleanup();
    return result;
}