#ifndef CHARTSERVER_H
#define CHARTSERVER_H

#include <muduo/net/TcpServer.h>
#include <muduo/net/EventLoop.h>

using namespace muduo;
using namespace muduo::net;

class ChatServer
{
public:
    ChatServer(EventLoop *_loop, const InetAddress &_listenAddr, const string &_nameArg);

    void Start();

private:
    void OnConnectionCallBack(const TcpConnectionPtr &_conn);

    void OnMessageCallBack(const TcpConnectionPtr &_conn, Buffer *_buffer, Timestamp _time);

private:
    TcpServer server_;
    EventLoop *loop_;
};

#endif