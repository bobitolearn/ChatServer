#include "ui_controller.h"
#include "public.h"
#include "json.hpp"

#include <iostream>

using json = nlohmann::json;

void UIController::ShowWelcomeBanner()
{
    std::cout << "\n"
              << "  ╔══════════════════════════════╗\n"
              << "  ║       Chat Client v1.0       ║\n"
              << "  ╚══════════════════════════════╝\n"
              << std::endl;
}

void UIController::ShowMainMenu()
{
    std::cout << "========================\n"
              << "1. login\n"
              << "2. register\n"
              << "3. quit\n"
              << "========================" << std::endl;
    std::cout << "choice: ";
}

void UIController::ShowChatMenu()
{
    std::cout << "========================\n"
              << "Type a command (type 'help' for list)" << std::endl;
}

void UIController::ShowCommandHelp()
{
    std::cout << "\n--- Supported Commands ---\n"
              << "  help                  Show this help\n"
              << "  chat:friendid:msg     One-on-one chat\n"
              << "  addfriend:friendid    Add a friend\n"
              << "  creategroup:name:desc Create a group\n"
              << "  addgroup:groupid      Join a group\n"
              << "  groupchat:gid:msg     Group chat\n"
              << "  loginout              Log out\n"
              << "---------------------------\n"
              << std::endl;
}

void UIController::ShowUserInfo(const User& user,
                                const std::vector<User>& friends,
                                const std::vector<Group>& groups)
{
    std::cout << "======================login user======================\n"
              << "current login user => id:" << user.GetId()
              << " name:" << user.GetName() << "\n"
              << "----------------------friend list---------------------\n";

    if (friends.empty())
    {
        std::cout << "  (no friends)\n";
    }
    else
    {
        for (const auto& f : friends)
        {
            std::cout << "  " << f.GetId() << " "
                      << f.GetName() << " "
                      << f.GetState() << "\n";
        }
    }

    std::cout << "----------------------group list----------------------\n";

    if (groups.empty())
    {
        std::cout << "  (no groups)\n";
    }
    else
    {
        for (const auto& g : groups)
        {
            std::cout << "  " << g.getId() << " "
                      << g.getName() << " "
                      << g.getDesc() << "\n";

            for (const auto& u : g.getUsers())
            {
                std::cout << "    " << u.GetId() << " "
                          << u.GetName() << " "
                          << u.GetState() << " "
                          << u.GetRole() << "\n";
            }
        }
    }

    std::cout << "======================================================\n"
              << std::endl;
}

void UIController::ShowOneChatMessage(const std::string& time, int userId,
                                      const std::string& name, const std::string& msg)
{
    std::cout << time << " [" << userId << "] "
              << name << " said: " << msg << std::endl;
}

void UIController::ShowGroupChatMessage(const std::string& time, int userId,
                                        const std::string& name, int groupId,
                                        const std::string& msg)
{
    std::cout << "[Group " << groupId << "] " << time
              << " [" << userId << "] " << name
              << " said: " << msg << std::endl;
}

void UIController::ShowOfflineMessages(const std::vector<std::string>& messages)
{
    if (messages.empty())
        return;

    std::cout << "\n--- Offline Messages ---\n";

    for (const auto& str : messages)
    {
        try
        {
            json js = json::parse(str);
            if (js["msgid"].get<int>() == ONE_CHAT_MSG)
            {
                ShowOneChatMessage(
                    js["time"].get<std::string>(),
                    js["id"].get<int>(),
                    js["name"].get<std::string>(),
                    js["msg"].get<std::string>());
            }
            else
            {
                ShowGroupChatMessage(
                    js["time"].get<std::string>(),
                    js["id"].get<int>(),
                    js["name"].get<std::string>(),
                    js["groupid"].get<int>(),
                    js["msg"].get<std::string>());
            }
        }
        catch (...)
        {
            std::cerr << "  [corrupted offline message]\n";
        }
    }

    std::cout << "------------------------\n"
              << std::endl;
}

void UIController::ShowError(const std::string& msg)
{
    std::cerr << "[ERROR] " << msg << std::endl;
}

void UIController::ShowInfo(const std::string& msg)
{
    std::cout << "[INFO] " << msg << std::endl;
}

void UIController::ShowPrompt(const std::string& prompt)
{
    std::cout << prompt;
    std::cout.flush();
}

void UIController::ShowDivider(const std::string& title)
{
    if (title.empty())
    {
        std::cout << "========================\n";
    }
    else
    {
        std::cout << "========" << title << "========\n";
    }
}