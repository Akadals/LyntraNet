// SPDX-License-Identifier: MPL-2.0
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <winsock2.h>
#include <ws2tcpip.h>
#include <charconv>
#include <string>
#include <string_view>
#include "TestEchoConsole.h"

namespace
{
template<typename T>
bool ParseNumber(std::string_view text, T& value)
{
    const auto end = text.data() + text.size();
    const auto [ptr, error] = std::from_chars(text.data(), end, value);
    return error == std::errc{} && ptr == end;
}

bool ParseAddress(std::string ip, unsigned short port, SOCKADDR_INET& server)
{
    if (InetPtonA(AF_INET, ip.c_str(), &server.Ipv4.sin_addr) == 1)
    {
        server.Ipv4.sin_family = AF_INET;
        server.Ipv4.sin_port = htons(port);
        return true;
    }

    if (ip.starts_with('[') && ip.ends_with(']'))
        ip = ip.substr(1, ip.size() - 2);

    unsigned long scope = 0;
    if (const auto pos = ip.find('%'); pos != std::string::npos)
    {
        if (!ParseNumber(std::string_view(ip).substr(pos + 1), scope))
            return false;
        ip.resize(pos);
    }

    if (InetPtonA(AF_INET6, ip.c_str(), &server.Ipv6.sin6_addr) != 1)
        return false;

    server.Ipv6.sin6_family = AF_INET6;
    server.Ipv6.sin6_port = htons(port);
    server.Ipv6.sin6_scope_id = scope;
    return true;
}

int RunClient(const char* ip, unsigned short port)
{
    SOCKADDR_INET server{};
    if (!ParseAddress(ip, port, server))
    {
        std::cerr << "Invalid IPv4 or IPv6 address: " << ip << '\n';
        return 1;
    }

    const SOCKET sock = socket(server.si_family, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET)
    {
        std::cerr << "socket failed: " << WSAGetLastError() << '\n';
        return 1;
    }

    const bool ipv6 = server.si_family == AF_INET6;
    const int length = ipv6 ? sizeof(server.Ipv6) : sizeof(server.Ipv4);
    std::cout << "Connecting via " << (ipv6 ? "IPv6" : "IPv4")
              << " to " << ip << " on port " << port << "...\n" << std::flush;

    int result = 1;
    if (connect(sock, reinterpret_cast<const sockaddr*>(&server), length) == SOCKET_ERROR)
        std::cerr << "connect failed: " << WSAGetLastError() << '\n';
    else
    {
        std::cout << "Connected.\n";
        result = RunChatConsole(sock);
    }

    closesocket(sock);
    return result;
}
}

int main(int argc, char* argv[])
{
    if (argc != 4 || std::string_view(argv[1]) != "--Connect")
    {
        std::cerr << "Usage: TestClient.exe --Connect <IP> <port>\n"
                  << "  IPv4: TestClient.exe --Connect 127.0.0.1 8000\n"
                  << "  IPv6: TestClient.exe --Connect ::1 8000\n";
        return 1;
    }

    unsigned short port{};
    if (!ParseNumber(argv[3], port) || port == 0)
    {
        std::cerr << "Invalid port. Enter a number from 1 to 65535.\n";
        return 1;
    }

    WSADATA data{};
    const int error = WSAStartup(MAKEWORD(2, 2), &data);
    if (error != 0)
    {
        std::cerr << "WSAStartup failed: " << error << '\n';
        return 1;
    }

    const int result = RunClient(argv[2], port);
    WSACleanup();
    return result;
}
