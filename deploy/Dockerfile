# 基础镜像：Ubuntu + C++编译环境
FROM ubuntu:22.04

# 设置工作目录
WORKDIR /app

# 安装依赖
RUN apt-get update && apt-get install -y \
    g++ \
    cmake \
    libboost-all-dev \
    libmysqlclient-dev \
    libhiredis-dev \
    && rm -rf /var/lib/apt/lists/*

# 设置环境变量（默认值，可通过docker-compose覆盖）
ENV MYSQL_HOST=mysql
ENV MYSQL_PORT=3306
ENV MYSQL_USER=root
ENV MYSQL_PASSWORD=123456
ENV MYSQL_DB=chat
ENV REDIS_HOST=redis
ENV REDIS_PORT=6379

# 暴露端口
EXPOSE 6000

# 默认启动命令（调试模式下由docker-compose覆盖）
CMD ["bash"]