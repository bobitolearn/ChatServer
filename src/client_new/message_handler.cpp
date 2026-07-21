#include "message_handler.h"
#include <iostream>

void MessageHandler::RegisterHandler(int msgType, MsgCallback callback)
{
    handlers_[msgType] = std::move(callback);
}

void MessageHandler::ProcessMessage(const std::string& rawData)
{
    if (rawData.empty())
        return;

    try
    {
        json js = json::parse(rawData);
        if (!js.contains("msgid"))
        {
            std::cerr << "[MessageHandler] message missing 'msgid' field" << std::endl;
            return;
        }

        int msgType = js["msgid"].get<int>();
        auto it = handlers_.find(msgType);
        if (it != handlers_.end())
        {
            it->second(js);
        }
        else
        {
            std::cerr << "[MessageHandler] no handler for msgid=" << msgType << std::endl;
        }
    }
    catch (const json::parse_error& e)
    {
        std::cerr << "[MessageHandler] JSON parse error: " << e.what() << std::endl;
    }
}