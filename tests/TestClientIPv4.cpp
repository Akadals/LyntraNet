
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <winsock2.h>
#include <ws2tcpip.h>

#include <iostream>
#include <string>
#include <thread>
#include <atomic>

#pragma comment(lib, "ws2_32.lib")

constexpr const char* SERVER_IP = "192.168.201.213";
constexpr unsigned short SERVER_PORT = 8000;
constexpr int BUFFER_SIZE = 8192;

std::atomic<bool> g_running{ true };

void RecvThread(SOCKET sock)
{
    char buffer[BUFFER_SIZE];

    while (g_running)
    {
        int recvBytes = recv(sock, buffer, sizeof(buffer), 0);

        if (recvBytes > 0)
        {
            std::cout << "[Recv] "
                << std::string(buffer, recvBytes)
                << '\n';
        }
        else if (recvBytes == 0)
        {
            std::cout << "[INFO] Server disconnected.\n";
            break;
        }
        else
        {
            if (g_running)
            {
                std::cerr << "[ERROR] recv: "
                    << WSAGetLastError() << '\n';
            }

            break;
        }
    }

    g_running = false;
}

int main()
{
    WSADATA wsaData{};

    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);

    if (result != 0)
    {
        std::cerr << "[ERROR] WSAStartup: "
            << result << '\n';
        return -1;
    }

    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (sock == INVALID_SOCKET)
    {
        std::cerr << "[ERROR] socket: "
            << WSAGetLastError() << '\n';

        WSACleanup();
        return -1;
    }

    sockaddr_in serverAddr{};

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(SERVER_PORT);

    if (inet_pton(AF_INET, SERVER_IP, &serverAddr.sin_addr) != 1)
    {
        std::cerr << "[ERROR] Invalid IPv4 address.\n";

        closesocket(sock);
        WSACleanup();
        return -1;
    }

    if (connect(
        sock,
        reinterpret_cast<sockaddr*>(&serverAddr),
        sizeof(serverAddr)) == SOCKET_ERROR)
    {
        std::cerr << "[ERROR] connect: "
            << WSAGetLastError() << '\n';

        closesocket(sock);
        WSACleanup();
        return -1;
    }

    std::cout << "[INFO] Connected to "
        << SERVER_IP << ':'
        << SERVER_PORT << '\n';

    std::thread recvThread(RecvThread, sock);

    std::string message;

    while (g_running && std::getline(std::cin, message))
    {
        if (!g_running || message == "/exit")
            break;

        if (message.empty())
            continue;
        message.push_back('\n');

        int totalSent = 0;
        int messageSize = static_cast<int>(message.size());

        while (totalSent < messageSize)
        {
            int sentBytes = send(
                sock,
                message.data() + totalSent,
                messageSize - totalSent,
                0);

            if (sentBytes <= 0)
            {
                std::cerr << "[ERROR] send: "
                    << WSAGetLastError() << '\n';

                g_running = false;
                break;
            }

            totalSent += sentBytes;
        }
    }

    g_running = false;

    shutdown(sock, SD_BOTH);

    if (recvThread.joinable())
        recvThread.join();

    closesocket(sock);
    WSACleanup();

    return 0;
}
