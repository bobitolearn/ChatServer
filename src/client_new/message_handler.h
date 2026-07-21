#pragma once

#include <string>
#include <functional>
#include <unordered_map>

#include "json.hpp"

using json = nlohmann::json;

class MessageHandler
{
public:
    using MsgCallback = std::function<void(const json& js)>;

    void RegisterHandler(int msgType, MsgCallback callback);

    void ProcessMessage(const std::string& rawData);

private:
    std::unordered_map<int, MsgCallback> handlers_;
};