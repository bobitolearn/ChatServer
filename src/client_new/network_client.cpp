#include "network_client.h"
#include <iostream>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

NetworkClient::NetworkClient()
    : sockfd_(-1)
    , connected_(false)
    , running_(false)
{
}

NetworkClient::~NetworkClient()
{
    StopReceiveLoop();
    Disconnect();
}

bool NetworkClient::CreateSocket()
{
    sockfd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd_ < 0)
    {
        if (onError_)
            onError_("socket create failed");
        return false;
    }

    int optval = 1;
    setsockopt(sockfd_, SOL_SOCKET, SO_KEEPALIVE, &optval, sizeof(optval));

    return true;
}

bool NetworkClient::Connect(const std::string& ip, uint16_t port)
{
    if (connected_.load())
    {
        std::cerr << "already connected" << std::endl;
        return false;
    }

    if (!CreateSocket())
        return false;

    sockaddr_in serverAddr;
    std::memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);

    if (inet_pton(AF_INET, ip.c_str(), &serverAddr.sin_addr) <= 0)
    {
        if (onError_)
            onError_("invalid IP address: " + ip);
        close(sockfd_);
        sockfd_ = -1;
        return false;
    }

    if (connect(sockfd_, (sockaddr*)&serverAddr, sizeof(serverAddr)) < 0)
    {
        if (onError_)
            onError_("connect server error: " + ip + ":" + std::to_string(port));
        close(sockfd_);
        sockfd_ = -1;
        return false;
    }

    connected_.store(true);
    return true;
}

void NetworkClient::Disconnect()
{
    if (!connected_.load())
        return;

    connected_.store(false);
    running_.store(false);

    if (sockfd_ >= 0)
    {
        shutdown(sockfd_, SHUT_RDWR);
        close(sockfd_);
        sockfd_ = -1;
    }
}

bool NetworkClient::Send(const std::string& data)
{
    if (!connected_.load())
    {
        if (onError_)
            onError_("send failed: not connected");
        return false;
    }

    if (data.empty())
        return false;

    int totalSent = 0;
    int remaining = static_cast<int>(data.size());
    const char* buf = data.c_str();

    while (remaining > 0)
    {
        int n = send(sockfd_, buf + totalSent, remaining, MSG_NOSIGNAL);
        if (n <= 0)
        {
            if (onError_)
                onError_("send data error, connection may be lost");
            connected_.store(false);
            return false;
        }
        totalSent += n;
        remaining -= n;
    }

    return true;
}

void NetworkClient::StartReceiveLoop()
{
    if (running_.load())
        return;

    running_.store(true);
    recvThread_ = std::thread(&NetworkClient::ReceiveLoop, this);
}

void NetworkClient::StopReceiveLoop()
{
    running_.store(false);
    if (recvThread_.joinable())
        recvThread_.join();
}

void NetworkClient::ReceiveLoop()
{
    char buffer[4096];

    while (running_.load() && connected_.load())
    {
        std::memset(buffer, 0, sizeof(buffer));
        int len = recv(sockfd_, buffer, sizeof(buffer) - 1, 0);

        if (len <= 0)
        {
            if (connected_.load() && onError_)
                onError_("server disconnected");
            connected_.store(false);
            break;
        }

        if (onReceive_)
            onReceive_(std::string(buffer, len));
    }
}