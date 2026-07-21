#pragma once

#include <string>
#include <functional>
#include <unordered_map>

struct CommandInfo
{
    std::string name;
    std::string description;
    std::string format;
};

class CommandHandler
{
public:
    using CmdCallback = std::function<void(const std::string& args)>;

    void Register(const std::string& name, const std::string& description,
                  const std::string& format, CmdCallback callback);

    bool Execute(const std::string& line);
    void ShowHelp() const;

private:
    struct Entry
    {
        CommandInfo info;
        CmdCallback callback;
    };

    std::unordered_map<std::string, Entry> commands_;
};