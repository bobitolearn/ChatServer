#include <functional>
#include <string>

#include "json.hpp"
#include "ChatServer.h"
#include "ChatService.h"

using namespace std::placeholders;
using json = nlohmann::json;

ChatServer::ChatServer(EventLoop* _loop, const InetAddress& _listenAddr, const string& _nameArg)
    : server_(_loop, _listenAddr, _nameArg)
    , loop_(_loop)
{
    server_.setConnectionCallback(std::bind(&ChatServer::OnConnectionCallBack, this, _1));
    server_.setMessageCallback(std::bind(&ChatServer::OnMessageCallBack, this, _1, _2, _3));
    server_.setThreadNum(4);
}

void ChatServer::Start()
{
    server_.start();
}

void ChatServer::OnConnectionCallBack(const TcpConnectionPtr& _conn)
{
    if (!_conn->connected())
    {
        ChatService::GetInstance()->ClientCloseException(_conn);
        _conn->shutdown();
    }
}

void ChatServer::OnMessageCallBack(const TcpConnectionPtr& _conn, Buffer* _buffer, Timestamp _time)
{
    std::string buf = _buffer->retrieveAllAsString();

    json js = json::parse(buf);

    auto msgHandler = ChatService::GetInstance()->GetHandler(js["msgid"].get<int>());

    msgHandler(_conn, js, _time);
}
