#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>

#include <algorithm>
#include <atomic>
#include <functional>
#include <iostream>
#include <string>
#include <string_view>
#include <thread>

#ifdef _MSC_VER
#pragma comment(lib, "Ws2_32.lib")
#endif

namespace {

    constexpr unsigned short ServerPort = 8000;
    constexpr int BufferSize = 4096;

    bool SendAll(SOCKET socket, std::string_view message)
    {
        while (!message.empty()) {
            const auto chunkSize = std::min(message.size(), std::size_t{ BufferSize });
            const int sent = send(socket, message.data(), static_cast<int>(chunkSize), 0);

            if (sent == SOCKET_ERROR) {
                std::cerr << "send failed: " << WSAGetLastError() << '\n';
                return false;
            }
            if (sent == 0) {
                std::cerr << "send made no progress.\n";
                return false;
            }

            message.remove_prefix(static_cast<std::size_t>(sent));
        }

        return true;
    }

    void ReceiveMessages(SOCKET socket, std::atomic_bool& connected)
    {
        char buffer[BufferSize];

        while (connected.load()) {
            fd_set readable;
            FD_ZERO(&readable);
            FD_SET(socket, &readable);

            // Wake periodically so the receiver can exit after /quit.
            timeval timeout{ 0, 200'000 };
            const int ready = select(0, &readable, nullptr, nullptr, &timeout);

            if (ready == SOCKET_ERROR) {
                std::cerr << "select failed: " << WSAGetLastError() << '\n';
                break;
            }
            if (ready == 0 || !connected.load()) {
                continue;
            }

            const int received = recv(socket, buffer, BufferSize, 0);
            if (received == SOCKET_ERROR) {
                std::cerr << "recv failed: " << WSAGetLastError() << '\n';
                break;
            }
            if (received == 0) {
                break;
            }

            std::cout.write(buffer, received).flush();
        }

        if (connected.exchange(false)) {
            std::cerr << "\nConnection closed. Press Enter to exit.\n";
        }
    }

    int RunClient()
    {
        const SOCKET socket = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (socket == INVALID_SOCKET) {
            std::cerr << "socket failed: " << WSAGetLastError() << '\n';
            return 1;
        }

        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(ServerPort);
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

        if (connect(socket, reinterpret_cast<const sockaddr*>(&address),
            static_cast<int>(sizeof(address))) == SOCKET_ERROR) {
            std::cerr << "connect failed: " << WSAGetLastError() << '\n';
            closesocket(socket);
            return 1;
        }

        std::cout << "Connected to 127.0.0.1:" << ServerPort
            << ". Type /quit to exit.\n";

        std::atomic_bool connected{ true };
        std::thread receiver(ReceiveMessages, socket, std::ref(connected));

        int result = 0;
        std::string line;

        while (connected.load() && std::getline(std::cin, line)) {
            if (!connected.load() || line == "/quit") {
                break;
            }

            line.push_back('\n');
            if (!SendAll(socket, line)) {
                result = 1;
                break;
            }
        }

        connected.store(false);
        receiver.join();
        shutdown(socket, SD_SEND);
        closesocket(socket);
        return result;
    }

}

int main()
{
    WSADATA data{};
    const int error = WSAStartup(MAKEWORD(2, 2), &data);

    if (error != 0) {
        std::cerr << "WSAStartup failed: " << error << '\n';
        return 1;
    }

    const int result = RunClient();
    WSACleanup();
    return result;
}