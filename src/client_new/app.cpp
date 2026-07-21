#include "app.h"
#include "public.h"
#include "ui_controller.h"

#include <iostream>
#include <chrono>
#include <ctime>
#include <cstring>
#include <limits>

static std::string GetCurrentTime()
{
    auto tt = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    struct tm* ptm = localtime(&tt);
    char date[60] = {0};
    sprintf(date, "%d-%02d-%02d %02d:%02d:%02d",
            (int)ptm->tm_year + 1900, (int)ptm->tm_mon + 1, (int)ptm->tm_mday,
            (int)ptm->tm_hour, (int)ptm->tm_min, (int)ptm->tm_sec);
    return std::string(date);
}

App::App()
{
    RegisterMessageHandlers();
    RegisterCommands();

    network_.SetReceiveCallback([this](const std::string& data) {
        OnNetworkReceive(data);
    });

    network_.SetErrorCallback([this](const std::string& error) {
        OnNetworkError(error);
    });
}

App::~App()
{
    Disconnect();
}

void App::RegisterMessageHandlers()
{
    msgHandler_.RegisterHandler(ONE_CHAT_MSG,
        [this](const json& js) { HandleOneChatMessage(js); });

    msgHandler_.RegisterHandler(GROUP_CHAT_MSG,
        [this](const json& js) { HandleGroupChatMessage(js); });

    msgHandler_.RegisterHandler(LOGIN_MSG_ACK,
        [this](const json& js) { HandleLoginResponse(js); });

    msgHandler_.RegisterHandler(REG_MSG_ACK,
        [this](const json& js) { HandleRegisterResponse(js); });
}

void App::RegisterCommands()
{
    cmdHandler_.Register("help", "Show all supported commands",
        "help", [this](const std::string& s) { CmdHelp(s); });

    cmdHandler_.Register("chat", "One-on-one chat",
        "chat:friendid:message", [this](const std::string& s) { CmdChat(s); });

    cmdHandler_.Register("addfriend", "Add a friend",
        "addfriend:friendid", [this](const std::string& s) { CmdAddFriend(s); });

    cmdHandler_.Register("creategroup", "Create a group",
        "creategroup:groupname:groupdesc", [this](const std::string& s) { CmdCreateGroup(s); });

    cmdHandler_.Register("addgroup", "Join a group",
        "addgroup:groupid", [this](const std::string& s) { CmdAddGroup(s); });

    cmdHandler_.Register("groupchat", "Group chat",
        "groupchat:groupid:message", [this](const std::string& s) { CmdGroupChat(s); });

    cmdHandler_.Register("loginout", "Log out",
        "loginout", [this](const std::string& s) { CmdLoginOut(s); });
}

bool App::Connect(const std::string& ip, uint16_t port)
{
    UIController::ShowInfo("Connecting to " + ip + ":" + std::to_string(port) + " ...");

    if (!network_.Connect(ip, port))
    {
        UIController::ShowError("Failed to connect to server");
        return false;
    }

    network_.StartReceiveLoop();
    UIController::ShowInfo("Connected successfully");
    return true;
}

void App::Disconnect()
{
    network_.StopReceiveLoop();
    network_.Disconnect();
}

void App::Run()
{
    UIController::ShowWelcomeBanner();

    while (network_.IsConnected())
    {
        UIController::ShowMainMenu();
        int choice = 0;
        std::cin >> choice;
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        switch (choice)
        {
        case 1:
            ProcessLogin();
            if (loginSuccess_)
                ProcessChatLoop();
            break;
        case 2:
            ProcessRegister();
            break;
        case 3:
            Disconnect();
            UIController::ShowInfo("Goodbye!");
            return;
        default:
            UIController::ShowError("Invalid choice, please enter 1-3");
            break;
        }
    }
}

bool App::SendJson(const json& js)
{
    std::string data = js.dump();
    return network_.Send(data);
}

// ==================== 业务实现 ====================

void App::ProcessLogin()
{
    int userId = 0;
    std::string password;

    UIController::ShowPrompt("userid: ");
    while (!(std::cin >> userId) || userId <= 0)
    {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        UIController::ShowError("Invalid userid, please enter a positive number");
        UIController::ShowPrompt("userid: ");
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    UIController::ShowPrompt("userpassword: ");
    std::getline(std::cin, password);

    if (password.empty())
    {
        UIController::ShowError("Password cannot be empty");
        return;
    }

    json js;
    js["msgid"] = LOGIN_MSG;
    js["id"] = userId;
    js["password"] = password;

    if (!SendJson(js))
    {
        UIController::ShowError("Failed to send login request");
        return;
    }

    std::unique_lock<std::mutex> lock(syncMutex_);
    loginSuccess_ = false;
    responseReady_ = false;

    syncCv_.wait_for(lock, std::chrono::seconds(5), [this] {
        return responseReady_ || !network_.IsConnected();
    });

    if (!loginSuccess_ || !network_.IsConnected())
    {
        UIController::ShowError("Login failed: " + lastServerMsg_);
        return;
    }
}

void App::ProcessRegister()
{
    std::string name;
    std::string password;

    UIController::ShowPrompt("username: ");
    std::getline(std::cin, name);

    if (name.empty())
    {
        UIController::ShowError("Username cannot be empty");
        return;
    }

    UIController::ShowPrompt("userpassword: ");
    std::getline(std::cin, password);

    if (password.empty())
    {
        UIController::ShowError("Password cannot be empty");
        return;
    }

    json js;
    js["msgid"] = REG_MSG;
    js["name"] = name;
    js["password"] = password;

    if (!SendJson(js))
    {
        UIController::ShowError("Failed to send register request");
        return;
    }

    std::unique_lock<std::mutex> lock(syncMutex_);
    responseReady_ = false;

    syncCv_.wait_for(lock, std::chrono::seconds(5), [this] {
        return responseReady_ || !network_.IsConnected();
    });

    if (lastErrno_ == 0)
    {
        UIController::ShowInfo(lastServerMsg_);
    }
    else
    {
        UIController::ShowError("Register failed: " + lastServerMsg_);
    }
}

void App::ProcessChatLoop()
{
    UIController::ShowChatMenu();

    char buffer[1024];
    while (loginSuccess_ && network_.IsConnected())
    {
        UIController::ShowPrompt("> ");
        std::cin.getline(buffer, 1024);

        if (std::cin.fail())
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            UIController::ShowError("Input too long");
            continue;
        }

        std::string line(buffer);
        if (line.empty())
            continue;

        cmdHandler_.Execute(line);
    }
}

// ==================== 网络回调 ====================

void App::OnNetworkError(const std::string& error)
{
    UIController::ShowError("Network: " + error);
    loginSuccess_ = false;
    responseReady_ = true;
    syncCv_.notify_all();
}

void App::OnNetworkReceive(const std::string& data)
{
    msgHandler_.ProcessMessage(data);
}

// ==================== 消息处理 ====================

void App::HandleLoginResponse(const json& js)
{
    std::lock_guard<std::mutex> lock(syncMutex_);

    if (js["errno"].get<int>() != 0)
    {
        lastServerMsg_ = js["errmsg"].get<std::string>();
        loginSuccess_ = false;
    }
    else
    {
        currentUser_.SetId(js["id"].get<int>());
        currentUser_.SetName(js["name"]);

        friendList_.clear();
        if (js.contains("friends"))
        {
            for (const auto& str : js["friends"])
            {
                json fj = json::parse(str.get<std::string>());
                User user;
                user.SetId(fj["id"].get<int>());
                user.SetName(fj["name"]);
                user.SetState(fj["state"]);
                friendList_.push_back(user);
            }
        }

        groupList_.clear();
        if (js.contains("groups"))
        {
            for (const auto& gstr : js["groups"])
            {
                json gj = json::parse(gstr.get<std::string>());
                Group group;
                group.setId(gj["id"].get<int>());
                group.setName(gj["groupname"]);
                group.setDesc(gj["groupdesc"]);

                for (const auto& ustr : gj["users"])
                {
                    json uj = json::parse(ustr.get<std::string>());
                    GroupUser gu;
                    gu.SetId(uj["id"].get<int>());
                    gu.SetName(uj["name"]);
                    gu.SetState(uj["state"]);
                    gu.SetRole(uj["role"]);
                    group.getUsers().push_back(gu);
                }
                groupList_.push_back(group);
            }
        }

        UIController::ShowUserInfo(currentUser_, friendList_, groupList_);

        if (js.contains("offlinemsg"))
        {
            UIController::ShowOfflineMessages(js["offlinemsg"].get<std::vector<std::string>>());
        }

        loginSuccess_ = true;
    }

    responseReady_ = true;
    syncCv_.notify_all();
}

void App::HandleRegisterResponse(const json& js)
{
    std::lock_guard<std::mutex> lock(syncMutex_);

    if (js["errno"].get<int>() != 0)
    {
        lastErrno_ = 1;
        lastServerMsg_ = "Name already exists";
    }
    else
    {
        lastErrno_ = 0;
        lastServerMsg_ = "Register success! Your userid is "
                         + std::to_string(js["id"].get<int>())
                         + ", do not forget it!";
    }

    responseReady_ = true;
    syncCv_.notify_all();
}

void App::HandleOneChatMessage(const json& js)
{
    UIController::ShowOneChatMessage(
        js["time"].get<std::string>(),
        js["id"].get<int>(),
        js["name"].get<std::string>(),
        js["msg"].get<std::string>());
}

void App::HandleGroupChatMessage(const json& js)
{
    UIController::ShowGroupChatMessage(
        js["time"].get<std::string>(),
        js["id"].get<int>(),
        js["name"].get<std::string>(),
        js["groupid"].get<int>(),
        js["msg"].get<std::string>());
}

// ==================== 命令处理 ====================

void App::CmdHelp(const std::string&)
{
    cmdHandler_.ShowHelp();
}

void App::CmdChat(const std::string& args)
{
    size_t colonPos = args.find(':');
    if (colonPos == std::string::npos)
    {
        UIController::ShowError("chat command invalid! Format: chat:friendid:message");
        return;
    }

    int friendId = atoi(args.substr(0, colonPos).c_str());
    std::string message = args.substr(colonPos + 1);

    if (friendId <= 0)
    {
        UIController::ShowError("Invalid friend id");
        return;
    }

    if (message.empty())
    {
        UIController::ShowError("Message cannot be empty");
        return;
    }

    json js;
    js["msgid"] = ONE_CHAT_MSG;
    js["id"] = currentUser_.GetId();
    js["name"] = currentUser_.GetName();
    js["toid"] = friendId;
    js["msg"] = message;
    js["time"] = GetCurrentTime();

    SendJson(js);
}

void App::CmdAddFriend(const std::string& args)
{
    int friendId = atoi(args.c_str());

    if (friendId <= 0)
    {
        UIController::ShowError("Invalid friend id");
        return;
    }

    json js;
    js["msgid"] = ADD_FRIEND_MSG;
    js["id"] = currentUser_.GetId();
    js["friendid"] = friendId;

    SendJson(js);
}

void App::CmdCreateGroup(const std::string& args)
{
    size_t colonPos = args.find(':');
    if (colonPos == std::string::npos)
    {
        UIController::ShowError("creategroup command invalid! Format: creategroup:groupname:groupdesc");
        return;
    }

    std::string groupName = args.substr(0, colonPos);
    std::string groupDesc = args.substr(colonPos + 1);

    json js;
    js["msgid"] = CREATE_GROUP_MSG;
    js["id"] = currentUser_.GetId();
    js["groupname"] = groupName;
    js["groupdesc"] = groupDesc;

    SendJson(js);
}

void App::CmdAddGroup(const std::string& args)
{
    int groupId = atoi(args.c_str());

    if (groupId <= 0)
    {
        UIController::ShowError("Invalid group id");
        return;
    }

    json js;
    js["msgid"] = ADD_GROUP_MSG;
    js["id"] = currentUser_.GetId();
    js["groupid"] = groupId;

    SendJson(js);
}

void App::CmdGroupChat(const std::string& args)
{
    size_t colonPos = args.find(':');
    if (colonPos == std::string::npos)
    {
        UIController::ShowError("groupchat command invalid! Format: groupchat:groupid:message");
        return;
    }

    int groupId = atoi(args.substr(0, colonPos).c_str());
    std::string message = args.substr(colonPos + 1);

    if (groupId <= 0)
    {
        UIController::ShowError("Invalid group id");
        return;
    }

    if (message.empty())
    {
        UIController::ShowError("Message cannot be empty");
        return;
    }

    json js;
    js["msgid"] = GROUP_CHAT_MSG;
    js["id"] = currentUser_.GetId();
    js["name"] = currentUser_.GetName();
    js["groupid"] = groupId;
    js["msg"] = message;
    js["time"] = GetCurrentTime();

    SendJson(js);
}

void App::CmdLoginOut(const std::string&)
{
    json js;
    js["msgid"] = LOGINOUT_MSG;
    js["id"] = currentUser_.GetId();

    SendJson(js);
    loginSuccess_ = false;
    UIController::ShowInfo("Logged out, returning to main menu...");
}