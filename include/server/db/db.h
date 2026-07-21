#pragma once

#include <mysql/mysql.h>
#include <string>
#include <queue>
#include <vector>
#include <mutex>
#include <condition_variable>

// MySQL 连接池（线程安全）
class ConnectionPool
{
public:
    static ConnectionPool* GetInstance();

    // 从连接池获取一个连接
    MYSQL* GetConnection();

    // 归还连接到连接池
    void ReleaseConnection(MYSQL* conn);

    // 初始化连接池
    void Init(const std::string& host, const std::string& user,
              const std::string& passwd, const std::string& db,
              unsigned int port = 3306, int poolSize = 8);

private:
    ConnectionPool() = default;
    ~ConnectionPool();
    ConnectionPool(const ConnectionPool&) = delete;
    ConnectionPool& operator=(const ConnectionPool&) = delete;

    std::queue<MYSQL*> connQueue_;
    std::mutex mutex_;
    std::condition_variable cv_;

    // 连接参数
    std::string host_;
    std::string user_;
    std::string passwd_;
    std::string db_;
    unsigned int port_ = 3306;

    MYSQL* CreateConnection();
};

// 数据库操作类（使用连接池）
class MySQL
{
public:
    MySQL();
    ~MySQL();

    // 连接数据库（从连接池获取）
    bool connect();

    // 更新操作
    bool update(std::string sql);

    // 查询操作
    MYSQL_RES* query(std::string sql);

    // 获取连接
    MYSQL* GetConnection();

private:
    MYSQL* _conn;
};