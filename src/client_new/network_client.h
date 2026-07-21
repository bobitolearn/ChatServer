#pragma once

#include <string>
#include <functional>
#include <thread>
#include <atomic>
#include <netinet/in.h>

class NetworkClient
{
public:
    using ReceiveCallback = std::function<void(const std::string& data)>;
    using ErrorCallback = std::function<void(const std::string& error)>;

    NetworkClient();
    ~NetworkClient();

    NetworkClient(const NetworkClient&) = delete;
    NetworkClient& operator=(const NetworkClient&) = delete;

    bool Connect(const std::string& ip, uint16_t port);
    void Disconnect();
    bool IsConnected() const { return connected_.load(); }
    int GetFd() const { return sockfd_; }

    bool Send(const std::string& data);

    void SetReceiveCallback(ReceiveCallback cb) { onReceive_ = std::move(cb); }
    void SetErrorCallback(ErrorCallback cb) { onError_ = std::move(cb); }

    void StartReceiveLoop();
    void StopReceiveLoop();

private:
    bool CreateSocket();
    void ReceiveLoop();

    int sockfd_;
    std::atomic<bool> connected_;
    std::atomic<bool> running_;
    std::thread recvThread_;

    ReceiveCallback onReceive_;
    ErrorCallback onError_;
};