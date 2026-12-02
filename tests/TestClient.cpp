#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <winsock2.h>
#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <chrono>
#include <thread>
#include <cstdint>

#ifdef _MSC_VER
#pragma comment(lib, "Ws2_32.lib")
#endif

namespace
{
    constexpr unsigned short ServerPort = 8000;

    constexpr int MaxClients = 50000;
    constexpr int MaxDuration = 30;

    constexpr auto SendInterval =
        std::chrono::milliseconds(250);

    struct DummyClient
    {
        SOCKET socket = INVALID_SOCKET;

        uint64_t sentMessages = 0;
        uint64_t sentBytes = 0;
    };

    std::vector<DummyClient> clients;

    bool ConnectClient()
    {
        SOCKET sock = socket(
            AF_INET,
            SOCK_STREAM,
            IPPROTO_TCP
        );

        if (sock == INVALID_SOCKET)
        {
            std::cerr << "socket failed: "
                << WSAGetLastError() << '\n';

            return false;
        }

        sockaddr_in address{};

        address.sin_family = AF_INET;
        address.sin_port = htons(ServerPort);
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

        if (connect(
            sock,
            reinterpret_cast<const sockaddr*>(&address),
            sizeof(address)) == SOCKET_ERROR)
        {
            std::cerr << "connect failed: "
                << WSAGetLastError() << '\n';

            closesocket(sock);

            return false;
        }

        // 송수신이 테스트 루프를 블로킹하지 않도록 설정
        u_long nonBlocking = 1;

        if (ioctlsocket(
            sock,
            FIONBIO,
            &nonBlocking) == SOCKET_ERROR)
        {
            closesocket(sock);
            return false;
        }

        clients.push_back({ sock, 0, 0 });

        return true;
    }

    void ConnectClients(int count)
    {
        if (count <= 0 ||
            count > MaxClients -
            static_cast<int>(clients.size()))
        {
            std::cerr << "Invalid client count.\n";
            return;
        }

        int success = 0;

        for (int i = 0; i < count; ++i)
        {
            if (ConnectClient())
            {
                ++success;
            }
        }

        std::cout << "[CONNECT] "
            << success << "/" << count
            << " connected.\n";
    }

    void DisconnectClients()
    {
        for (auto& client : clients)
        {
            if (client.socket == INVALID_SOCKET)
                continue;

            shutdown(client.socket, SD_BOTH);
            closesocket(client.socket);

            client.socket = INVALID_SOCKET;
        }

        clients.clear();

        std::cout << "[DISCONNECT] All clients closed.\n";
    }

    void PrintStatus()
    {
        uint64_t totalMessages = 0;
        uint64_t totalBytes = 0;
        int activeClients = 0;

        for (const auto& client : clients)
        {
            if (client.socket != INVALID_SOCKET)
                ++activeClients;

            totalMessages += client.sentMessages;
            totalBytes += client.sentBytes;
        }

        std::cout
            << "\n===== Client Status =====\n"
            << "Active Clients : " << activeClients << '\n'
            << "Sent Messages  : " << totalMessages << '\n'
            << "Sent Bytes     : " << totalBytes << '\n'
            << "=========================\n\n";
    }

    void CloseClient(DummyClient& client)
    {
        if (client.socket != INVALID_SOCKET)
        {
            closesocket(client.socket);
            client.socket = INVALID_SOCKET;
        }
    }

    // 에코 서버의 응답 수신
    void ReceiveResponse(DummyClient& client)
    {
        char buffer[4096];

        int received = recv(
            client.socket,
            buffer,
            sizeof(buffer),
            0
        );

        if (received == 0)
        {
            CloseClient(client);
        }
        else if (received == SOCKET_ERROR)
        {
            if (WSAGetLastError() != WSAEWOULDBLOCK)
            {
                CloseClient(client);
            }
        }
    }

    void RunLoadTest(int seconds)
    {
        if (seconds <= 0 || seconds > MaxDuration)
        {
            std::cerr << "Invalid test duration.\n";
            return;
        }

        if (clients.empty())
        {
            std::cerr << "No connected clients.\n";
            return;
        }

        const std::string message = "Dummy Test Message\n";

        const auto start =
            std::chrono::steady_clock::now();

        const auto end =
            start + std::chrono::seconds(seconds);

        std::cout << "[TEST] Started.\n";

        while (std::chrono::steady_clock::now() < end)
        {
            for (auto& client : clients)
            {
                if (client.socket == INVALID_SOCKET)
                    continue;

                int sent = send(
                    client.socket,
                    message.data(),
                    static_cast<int>(message.size()),
                    0
                );

                if (sent > 0)
                {
                    client.sentBytes += sent;

                    if (sent == message.size())
                    {
                        ++client.sentMessages;
                    }
                    else
                    {
                        // 불완전한 메시지 전송 시 연결 종료
                        CloseClient(client);
                        continue;
                    }
                }
                else if (sent == SOCKET_ERROR)
                {
                    if (WSAGetLastError() != WSAEWOULDBLOCK)
                    {
                        CloseClient(client);
                        continue;
                    }
                }

                ReceiveResponse(client);
            }

            std::this_thread::sleep_for(SendInterval);
        }

        std::cout << "[TEST] Finished.\n";

        PrintStatus();
    }

    void PrintHelp()
    {
        std::cout
            << "\n===== Dummy Client =====\n"
            << "/Connect n  : Connect clients\n"
            << "/Attack m   : Run load test\n"
            << "/Status     : Print status\n"
            << "/Disconnect : Disconnect all\n"
            << "/Help       : Print commands\n"
            << "/Quit       : Exit\n"
            << "========================\n\n";
    }

    void RunClient()
    {
        PrintHelp();

        std::string line;

        while (true)
        {
            std::cout << "> ";

            if (!std::getline(std::cin, line))
                break;

            std::istringstream stream(line);

            std::string command;
            int value = 0;

            stream >> command;

            if (command == "/Connect")
            {
                if (stream >> value)
                    ConnectClients(value);
            }
            else if (command == "/Attack")
            {
                if (stream >> value)
                    RunLoadTest(value);
            }
            else if (command == "/Status")
            {
                PrintStatus();
            }
            else if (command == "/Disconnect")
            {
                DisconnectClients();
            }
            else if (command == "/Help")
            {
                PrintHelp();
            }
            else if (command == "/Quit")
            {
                break;
            }
            else
            {
                std::cerr << "Unknown command.\n";
            }
        }

        DisconnectClients();
    }
}

int main()
{
    WSADATA data{};

    int error = WSAStartup(
        MAKEWORD(2, 2),
        &data
    );

    if (error != 0)
    {
        std::cerr << "WSAStartup failed: "
            << error << '\n';

        return 1;
    }

    RunClient();

    WSACleanup();

    return 0;
}