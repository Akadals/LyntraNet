// SPDX-License-Identifier: MPL-2.0
#pragma once

#include <algorithm>
#include <atomic>
#include <iostream>
#include <string>
#include <string_view>
#include <thread>

inline int RunChatConsole(SOCKET sock)
{
    std::cout << "Type a message or /quit to exit.\n" << std::flush;
    std::atomic<bool> stopping{false};
    int receiveResult = 0;
    std::thread receiver([&] {
        char buffer[8192];
        while (!stopping) {
            const int n = recv(sock, buffer, sizeof(buffer), 0);
            if (n > 0) {
                std::cout.write(buffer, n).flush();
                continue;
            }
            if (!stopping.exchange(true)) {
                if (n == SOCKET_ERROR) {
                    std::cerr << "recv failed: " << WSAGetLastError() << '\n';
                    receiveResult = 1;
                }
                std::cerr << "Disconnected. Press Enter to exit.\n";
            }
            break;
        }
    });

    int sendResult = 0;
    std::string message;
    while (!stopping && std::getline(std::cin, message)) {
        if (stopping || message == "/quit" || message == "/exit")
            break;
        if (message.empty())
            continue;
        message.push_back('\n');

        std::string_view pending(message);
        while (!pending.empty() && !stopping) {
            const int n = send(sock, pending.data(),
                static_cast<int>((std::min)(pending.size(), std::size_t{8192})), 0);
            if (n <= 0) {
                std::cerr << "send failed: " << (n == SOCKET_ERROR ? WSAGetLastError() : 0) << '\n';
                sendResult = 1;
                stopping = true;
                break;
            }
            pending.remove_prefix(static_cast<std::size_t>(n));
        }
    }

    stopping = true;
    shutdown(sock, SD_BOTH);
    receiver.join();
    return sendResult ? sendResult : receiveResult;
}
