# ChatServer

基于 muduo 网络库实现的聊天服务器。

这是一个个人学习项目，学习施磊老师的项目，用于参考学习 C++ 网络编程和服务端开发。

## 功能

项目实现了一个完整的聊天系统，包含以下功能：

- **用户系统**：注册、登录、在线状态管理
- **聊天功能**：一对一私聊、群组聊天
- **社交功能**：添加好友、创建群组、加入群组
- **消息管理**：离线消息存储与推送
- **分布式支持**：通过 Redis Pub/Sub 实现多服务器消息路由

## 技术栈

- C++11
- muduo 网络库
- MySQL
- Redis
- nlohmann/json

## 项目结构

```
ChatServerProject/
├── include/
│   ├── public.h           # 消息类型枚举
│   └── server/
│       ├── ChatServer.h   # 网络层封装
│       ├── ChatService.h  # 业务逻辑
│       ├── db/db.h        # MySQL连接池
│       ├── model/         # 数据模型
│       └── redis/redis.hpp
├── src/
│   ├── client_new/        # 客户端
│   └── server/            # 服务端
├── deploy/                # Docker配置
│   ├── Dockerfile
│   ├── docker-compose.yml
│   └── sql/init.sql
└── thirdparty/
    └── json.hpp
```

## 消息协议

客户端和服务端通过 JSON 通信，消息类型定义在 `include/public.h`：

| 消息类型 | 说明 |
|---------|------|
| LOGIN_MSG | 登录请求 |
| LOGIN_MSG_ACK | 登录响应 |
| LOGINOUT_MSG | 注销 |
| REG_MSG | 注册请求 |
| REG_MSG_ACK | 注册响应 |
| ONE_CHAT_MSG | 私聊 |
| ADD_FRIEND_MSG | 添加好友 |
| CREATE_GROUP_MSG | 创建群组 |
| ADD_GROUP_MSG | 加入群组 |
| GROUP_CHAT_MSG | 群聊 |

### 登录请求示例

```json
{
    "msgid": 1,
    "id": 123,
    "password": "xxx"
}
```

### 登录响应示例

```json
{
    "msgid": 2,
    "errno": 0,
    "id": 123,
    "name": "张三",
    "offlinemsg": ["..."],
    "friends": ["..."],
    "groups": ["..."]
}
```

## 数据库表

- `user` - 用户信息（id, name, password, state）
- `friend` - 好友关系（userid, friendid）
- `allgroup` - 群组信息（id, groupname, groupdesc）
- `groupuser` - 群成员（groupid, userid, role）
- `offlinemessage` - 离线消息（userid, message）

## 使用方式

客户端连接后，输入数字选择操作：
- 1 - 登录
- 2 - 注册  
- 3 - 退出

登录后支持的命令：
- `chat:friendid:message` - 私聊
- `addfriend:friendid` - 添加好友
- `creategroup:groupname:groupdesc` - 创建群组
- `addgroup:groupid` - 加入群组
- `groupchat:groupid:message` - 群聊
- `loginout` - 注销
- `help` - 帮助

## 部署

在 `deploy` 目录下运行 `docker-compose up -d` 即可启动服务。
需要先复制 `.env.example` 为 `.env` 并设置数据库密码。