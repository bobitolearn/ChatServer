#pragma once

#include <string>
#include <functional>
#include <unordered_map>
#include <vector>

#include "user.hpp"
#include "group.hpp"

class UIController
{
public:
    static void ShowWelcomeBanner();
    static void ShowMainMenu();
    static void ShowChatMenu();
    static void ShowCommandHelp();

    static void ShowUserInfo(const User& user,
                             const std::vector<User>& friends,
                             const std::vector<Group>& groups);

    static void ShowOneChatMessage(const std::string& time, int userId,
                                   const std::string& name, const std::string& msg);
    static void ShowGroupChatMessage(const std::string& time, int userId,
                                     const std::string& name, int groupId,
                                     const std::string& msg);
    static void ShowOfflineMessages(const std::vector<std::string>& messages);

    static void ShowError(const std::string& msg);
    static void ShowInfo(const std::string& msg);
    static void ShowPrompt(const std::string& prompt);
    static void ShowDivider(const std::string& title = "");
};