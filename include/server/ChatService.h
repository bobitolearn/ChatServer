#pragma once

#include <unordered_map>
#include <functional>
#include <muduo/net/TcpConnection.h>
#include <mutex>

#include "UserModel.h"
#include "json.hpp"
#include "OfflineMessageModel.h"
#include "FriendModel.h"
#include "groupmodel.hpp"
#include "group.hpp"
#include "redis.hpp"

using namespace muduo;
using namespace muduo::net;
using json = nlohmann::json;

using MsgHandler = std::function<void(const TcpConnectionPtr& _conn, json& _js, const Timestamp& _time)>;

class ChatService
{
public:
    static ChatService* GetInstance();

    void Login(const TcpConnectionPtr& _conn, json& _js, const Timestamp& _time);
    void Region(const TcpConnectionPtr& _conn, json& _js, const Timestamp& _time);
    void AddFriend(const TcpConnectionPtr& _conn, json& _js, const Timestamp& _time);
    MsgHandler GetHandler(int _msgId);
    void Reset();
    void ClientCloseException(const TcpConnectionPtr& _conn);
    void OneChat(const TcpConnectionPtr& _conn, json& _js, const Timestamp& _time);
    void LoginOut(const TcpConnectionPtr& _conn, json& _js, const Timestamp& _time);
    void CreateGroup(const TcpConnectionPtr& _conn, json& _js, const Timestamp& _time);
    void AddGroup(const TcpConnectionPtr& _conn, json& _js, const Timestamp& _time);
    void GroupChat(const TcpConnectionPtr& _conn, json& _js, const Timestamp& _time);
    void HandleRedisSubscribeMessage(int _userid, string _msg);

private:
    ChatService();
    bool IsConnectionValid(const TcpConnectionPtr& _conn);
    void routeMessage(int _userId, const std::string& _msg);

    std::unordered_map<int, MsgHandler> msgHandlerMap_;
    std::unordered_map<int, TcpConnectionPtr> userConnMap_;
    std::mutex connMutex_;

    UserModel           userModel_;
    OfflineMsgModel     offlineMsgModel_;
    FriendModel         friendModel_;
    GroupModel          groupModel_;
    Redis redis_;
};