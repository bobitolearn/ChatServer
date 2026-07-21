#include "redis.hpp"
#include <muduo/base/Logging.h>
#include <iostream>
using namespace std;

Redis::Redis()
    : _publish_context(nullptr), _subcribe_context(nullptr)
{
}

Redis::~Redis()
{
    if (_publish_context != nullptr)
    {
        redisFree(_publish_context);
    }

    if (_subcribe_context != nullptr)
    {
        redisFree(_subcribe_context);
    }
}

bool Redis::connect()
{
    const char* redisHost = std::getenv("REDIS_HOST");
    const char* redisPort = std::getenv("REDIS_PORT");
    std::string host = redisHost ? std::string(redisHost) : "127.0.0.1";
    int port = redisPort ? std::stoi(redisPort) : 6379;

    _publish_context = redisConnect(host.c_str(), port);
    if (nullptr == _publish_context)
    {
        LOG_ERROR << "connect redis failed!";
        return false;
    }

    _subcribe_context = redisConnect(host.c_str(), port);
    if (nullptr == _subcribe_context)
    {
        LOG_ERROR << "connect redis failed!";
        return false;
    }

    // 在单独的线程中，监听通道上的事件，有消息给业务层进行上报
    thread t([&]() {
        observer_channel_message();
        });
    t.detach();

    LOG_INFO << "connect redis-server success!";

    return true;
}

// 向redis指定的通道channel发布消息
bool Redis::publish(int channel, string message)
{
    if (!_publish_context) return false;

    std::lock_guard<std::mutex> lock(_publish_mutex);
    redisReply* reply = (redisReply*)redisCommand(_publish_context, "PUBLISH %d %s", channel, message.c_str());
    if (nullptr == reply)
    {
        LOG_ERROR << "publish command failed!";
        return false;
    }
    freeReplyObject(reply);
    return true;
}

// 向redis指定的通道subscribe订阅消息
bool Redis::subscribe(int channel)
{
    if (!_subcribe_context) return false;

    // SUBSCRIBE命令本身会造成线程阻塞等待通道里面发生消息，这里只做订阅通道，不接收通道消息
    // 通道消息的接收专门在observer_channel_message函数中的独立线程中进行
    // 只负责发送命令，不阻塞接收redis server响应消息，否则和notifyMsg线程抢占响应资源
    std::lock_guard<std::mutex> lock(_subcribe_mutex);
    if (REDIS_ERR == redisAppendCommand(this->_subcribe_context, "SUBSCRIBE %d", channel))
    {
        LOG_ERROR << "subscribe command failed!";
        return false;
    }
    // redisBufferWrite可以循环发送缓冲区，直到缓冲区数据发送完毕（done被置为1）
    int done = 0;
    while (!done)
    {
        if (REDIS_ERR == redisBufferWrite(this->_subcribe_context, &done))
        {
            LOG_ERROR << "subscribe command failed!";
            return false;
        }
    }
    return true;
}

// 向redis指定的通道unsubscribe取消订阅消息
bool Redis::unsubscribe(int channel)
{
    if (!_subcribe_context) return false;

    std::lock_guard<std::mutex> lock(_subcribe_mutex);
    if (REDIS_ERR == redisAppendCommand(this->_subcribe_context, "UNSUBSCRIBE %d", channel))
    {
        LOG_ERROR << "unsubscribe command failed!";
        return false;
    }
    // redisBufferWrite可以循环发送缓冲区，直到缓冲区数据发送完毕（done被置为1）
    int done = 0;
    while (!done)
    {
        if (REDIS_ERR == redisBufferWrite(this->_subcribe_context, &done))
        {
            LOG_ERROR << "unsubscribe command failed!";
            return false;
        }
    }
    return true;
}

// 在独立线程中接收订阅通道中的消息
void Redis::observer_channel_message()
{
    // 设置超时时间500ms，避免 redisGetReply 阻塞时长期占锁，导致 subscribe/unsubscribe 饥饿
    struct timeval tv = {0, 500000};
    redisSetTimeout(this->_subcribe_context, tv);

    redisReply* reply = nullptr;
    while (true)
    {
        {
            std::lock_guard<std::mutex> lock(_subcribe_mutex);
            int ret = redisGetReply(this->_subcribe_context, (void**)&reply);
            if (ret != REDIS_OK)
            {
                // 可能是超时（无消息）或连接错误
                // 超时情况下 _subcribe_context->err 通常为0，继续循环即可
                reply = nullptr;
            }
        }

        // 在锁外处理回复，避免阻塞 subscribe/unsubscribe
        if (reply)
        {
            // 订阅收到的消息是一个带三元素的数组
            if (reply->element[2] != nullptr && reply->element[2]->str != nullptr)
            {
                // 给业务层上报通道上发生的消息
                if (_notify_message_handler)
                    _notify_message_handler(atoi(reply->element[1]->str), reply->element[2]->str);
            }

            freeReplyObject(reply);
            reply = nullptr;
        }
    }

    LOG_INFO << "observer_channel_message quit";
}

void Redis::init_notify_handler(function<void(int, string)> fn)
{
    this->_notify_message_handler = fn;
}