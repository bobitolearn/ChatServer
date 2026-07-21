#include <muduo/base/Logging.h>
#include <vector>

#include "db.h"

// 数据库配置信息（从环境变量读取，默认值用于本地开发）
static std::string server = []() {
    const char* env = std::getenv("MYSQL_HOST");
    return env ? std::string(env) : "127.0.0.1";
}();
static std::string user = []() {
    const char* env = std::getenv("MYSQL_USER");
    return env ? std::string(env) : "root";
}();
static std::string password = []() {
    const char* env = std::getenv("MYSQL_PASSWORD");
    return env ? std::string(env) : "";
}();
static std::string dbname = []() {
    const char* env = std::getenv("MYSQL_DB");
    return env ? std::string(env) : "chat";
}();

// ========== ConnectionPool 实现 ==========

ConnectionPool* ConnectionPool::GetInstance()
{
    static ConnectionPool pool;
    return &pool;
}

void ConnectionPool::Init(const std::string& host, const std::string& user,
                          const std::string& passwd, const std::string& db,
                          unsigned int port, int poolSize)
{
    host_ = host;
    user_ = user;
    passwd_ = passwd;
    db_ = db;
    port_ = port;

    std::vector<MYSQL*> conns;
    for (int i = 0; i < poolSize; ++i)
    {
        MYSQL* conn = CreateConnection();
        if (conn)
            conns.push_back(conn);
    }

    // 一次性批量入队，减少锁持有时间
    {
        std::lock_guard<std::mutex> lock(mutex_);
        for (auto* conn : conns)
            connQueue_.push(conn);
        cv_.notify_all();
    }

    LOG_INFO << "MySQL connection pool initialized, size: " << poolSize;
}

MYSQL* ConnectionPool::CreateConnection()
{
    MYSQL* conn = mysql_init(nullptr);
    if (!conn)
    {
        LOG_ERROR << "mysql_init failed";
        return nullptr;
    }

    MYSQL* p = mysql_real_connect(conn, host_.c_str(), user_.c_str(),
                                  passwd_.c_str(), db_.c_str(), port_, nullptr, 0);
    if (!p)
    {
        LOG_ERROR << "mysql_real_connect failed: " << mysql_error(conn);
        mysql_close(conn);
        return nullptr;
    }

    mysql_query(conn, "set names gbk");
    return conn;
}

MYSQL* ConnectionPool::GetConnection()
{
    std::unique_lock<std::mutex> lock(mutex_);

    // 懒初始化：首次调用时自动用默认配置初始化连接池
    // 先设置 host_ 标记初始化已开始（即便 Init 还未完成），防止重入
    if (host_.empty())
    {
        host_ = "__initializing__";  // 标记正在初始化，阻止其他线程重复Init
        lock.unlock();
        Init(server, user, password, dbname, 3306, 8);
        lock.lock();
    }

    // 等待直到有可用连接
    while (connQueue_.empty())
    {
        LOG_WARN << "Connection pool exhausted, waiting...";
        cv_.wait(lock);
    }

    MYSQL* conn = connQueue_.front();
    connQueue_.pop();

    // 检查连接是否仍然有效，无效则重建
    if (mysql_ping(conn) != 0)
    {
        mysql_close(conn);
        conn = CreateConnection();
    }

    return conn;
}

void ConnectionPool::ReleaseConnection(MYSQL* conn)
{
    if (!conn) return;

    std::lock_guard<std::mutex> lock(mutex_);
    connQueue_.push(conn);
    cv_.notify_one();
}

ConnectionPool::~ConnectionPool()
{
    std::lock_guard<std::mutex> lock(mutex_);
    while (!connQueue_.empty())
    {
        MYSQL* conn = connQueue_.front();
        connQueue_.pop();
        if (conn)
        {
            mysql_close(conn);
        }
    }
}

// ========== MySQL 实现 ==========

MySQL::MySQL()
    : _conn(nullptr)
{
}

MySQL::~MySQL()
{
    if (_conn != nullptr)
        ConnectionPool::GetInstance()->ReleaseConnection(_conn);
}

bool MySQL::connect()
{
    _conn = ConnectionPool::GetInstance()->GetConnection();
    return _conn != nullptr;
}

// 更新操作
bool MySQL::update(std::string sql)
{
    if (mysql_query(_conn, sql.c_str()))
    {
        LOG_ERROR << sql << " update failed!";
        return false;
    }
    return true;
}

// 查询操作
MYSQL_RES* MySQL::query(std::string sql)
{
    if (mysql_query(_conn, sql.c_str()))
    {
        LOG_ERROR << sql << " query failed!";
        return nullptr;
    }
    return mysql_use_result(_conn);
}

// 获取连接
MYSQL* MySQL::GetConnection()
{
    return _conn;
}