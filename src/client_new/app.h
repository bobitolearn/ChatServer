#pragma once

#include <string>
#include <vector>
#include <atomic>
#include <condition_variable>
#include <mutex>

#include "network_client.h"
#include "message_handler.h"
#include "command_handler.h"

#include "user.hpp"
#include "group.hpp"

class App
{
public:
    App();
    ~App();

    App(const App&) = delete;
    App& operator=(const App&) = delete;

    bool Connect(const std::string& ip, uint16_t port);
    void Disconnect();
    void Run();

private:
    void RegisterMessageHandlers();
    void RegisterCommands();

    void OnNetworkError(const std::string& error);
    void OnNetworkReceive(const std::string& data);

    void HandleLoginResponse(const json& js);
    void HandleRegisterResponse(const json& js);
    void HandleOneChatMessage(const json& js);
    void HandleGroupChatMessage(const json& js);

    void ProcessLogin();
    void ProcessRegister();
    void ProcessChatLoop();

    void CmdHelp(const std::string& args);
    void CmdChat(const std::string& args);
    void CmdAddFriend(const std::string& args);
    void CmdCreateGroup(const std::string& args);
    void CmdAddGroup(const std::string& args);
    void CmdGroupChat(const std::string& args);
    void CmdLoginOut(const std::string& args);

    bool SendJson(const json& js);

    NetworkClient network_;
    MessageHandler msgHandler_;
    CommandHandler cmdHandler_;

    User currentUser_;
    std::vector<User> friendList_;
    std::vector<Group> groupList_;

    std::mutex syncMutex_;
    std::condition_variable syncCv_;
    bool loginSuccess_ = false;
    std::string lastServerMsg_;
    bool responseReady_ = false;
    int lastErrno_ = 0;
};