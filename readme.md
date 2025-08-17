# 集群聊天服务器项目文档

## 一、集群聊天服务器整体架构介绍

### 关键节点关系
1. 两个用户在客户端登录，向nginx发起连接请求，其连接被分配到server:6001和server:6003，客户端登录后，其服务器自动向redis订阅客户端id对应的channel。
2. 客户端发出的所有数据均被格式化后，由nginx转发给对应的server处理
3. 对于需要持久化的信息，server会将其写入DB
4. 对于发送的消息，server会将其publish到redis的接收者管道，通过subscribe时注册的回调函数将信息发送给接收方

## 二、项目部署说明

### 环境说明
- 操作系统：ubuntu24.04.1
- 必要依赖：g++, cmake, nginx, redis, mysql, muduo

### 配置项

#### Nginx（源码编译安装）
1. 确保环境中有pcre, openssl, zlib等库
2. 进入nginx源码根目录，执行下列命令（需要root权限）：
```bash
./configure --with-stream
make && make install
```
3. 编译完成后，默认安装在/usr/local/nginx目录
4. 修改配置文件/usr/local/nginx/conf/nginx.conf，新增以下内容：
```nginx
stream {
    upstream chat_servers {
        server 127.0.0.1:6000;
        server 127.0.0.1:6002;
    }
    server {
        listen 8001;
        proxy_pass chat_servers;
    }
}
```
5. 进入/usr/local/nginx/sbin执行：
```bash
nginx -s reload
```

#### Mysql
1. 按照源码中的db.cpp进行配置
2. 建立数据表

#### Redis
1. 执行命令自动安装并且启用：
```bash
sudo apt-get install redis-server
```
2. 可通过ps验证redis服务是否启用：
```bash
ps -ef | grep redis
```

### 部署说明
#### 服务器&客户端安装
```bash
cd ./build && ../autobuild.sh
```

#### 单独安装客户端
```bash
cd ./build && cmake .. && make ChatClient
```

#### 单独安装服务器
```bash
cd ./build && cmake .. && make ChatServer
```

#### 部署服务器
```bash
cd ../bin && ./ChatServer 127.0.0.1 6000
cd ../bin && ./ChatServer 127.0.0.1 6002
```

#### 客户端连接
```bash
cd ../bin && ./ChatClient 127.0.0.1 8001
```

## 三、项目总结

### 问题总览

#### 1. 稳定性

##### 1.1 历史消息存储
- 客户端本地存储：以好友id作为文件夹
- 使用sqlite嵌入式数据库
- 服务器存储：不常访问的消息存入mysql，时间长的消息可迁移至专门的文件服务器

##### 1.2 消息的可靠传输
TCP的确认机制存在局限性，需在业务层实现消息确认机制：
- 设置消息序列号
- 收到ACK确认消息成功传输
- 失败则重传，超过次数返回false

##### 1.3 数据明文传输的安全问题
仿照TLS握手过程加密传输：
- 客户端生成AES对称加密密钥
- 用服务器RSA公钥加密该密钥并发送
- 服务器用RSA私钥解密
- 后续通信使用该密钥进行对称加密

#### 2. 并发性
- 引入redis作为缓存减轻Mysql压力
- 实现数据库连接池，维护固定数量连接

#### 3. 技术融合
结合容器技术部署到云端，通过容器编排工具管理大型集群。