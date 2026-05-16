# epoll_chat_engineered

基于 Linux C++、非阻塞 socket、epoll LT/ET 双模式、用户态 Buffer 和长度协议实现的轻量级实时消息服务器。

## 功能

- 非阻塞 socket
- epoll LT / ET 双模式，可通过启动参数切换
- ET 下 accept/read/write 循环处理直到 EAGAIN
- 每连接输入/输出 Buffer
- 4 字节长度 + 消息体协议，处理 TCP 粘包和半包
- 房间群聊、私聊、在线用户、房间列表、统计信息
- benchmark 脚本

## 编译

```bash
make
```

## 运行 LT

```bash
./build/chat_server 5005 --mode=lt
```

## 运行 ET

```bash
./build/chat_server 5005 --mode=et
```

## 客户端

```bash
./build/chat_client 127.0.0.1 5005
```

命令：

```text
LOGIN alice
JOIN room1
MSG hello everyone
PRIVATE bob hello
ROOMS
USERS
STATS
QUIT
```

## 一键演示

```bash
make demo
```

## 压测

先启动服务端：

```bash
./build/chat_server 5005 --mode=et
```

另开终端：

```bash
python3 scripts/benchmark.py --host 127.0.0.1 --port 5005 --clients 100 --messages 5
```
