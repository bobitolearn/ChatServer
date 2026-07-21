#include "command_handler.h"
#include <iostream>

void CommandHandler::Register(const std::string& name, const std::string& description,
                              const std::string& format, CmdCallback callback)
{
    Entry entry;
    entry.info.name = name;
    entry.info.description = description;
    entry.info.format = format;
    entry.callback = std::move(callback);
    commands_[name] = std::move(entry);
}

bool CommandHandler::Execute(const std::string& line)
{
    if (line.empty())
        return false;

    size_t colonPos = line.find(':');
    std::string cmdName;
    std::string args;

    if (colonPos == std::string::npos)
    {
        cmdName = line;
        args = "";
    }
    else
    {
        cmdName = line.substr(0, colonPos);
        args = line.substr(colonPos + 1);
    }

    auto it = commands_.find(cmdName);
    if (it == commands_.end())
    {
        std::cerr << "invalid input command! Type 'help' for supported commands.\n";
        return false;
    }

    it->second.callback(args);
    return true;
}

void CommandHandler::ShowHelp() const
{
    std::cout << "\n--- Supported Commands ---\n";
    for (const auto& pair : commands_)
    {
        const auto& info = pair.second.info;
        std::cout << "  " << info.name << "\n"
                  << "      " << info.description << "\n"
                  << "      Format: " << info.format << "\n";
    }
    std::cout << "---------------------------\n\n";
}