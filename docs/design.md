# 设计说明：工程增强版

## 模块划分

- `TcpServer`：服务器主逻辑，负责监听、事件分发、连接生命周期管理。
- `Epoller`：封装 epoll_create1、epoll_ctl、epoll_wait，并支持 LT/ET 模式切换。
- `Connection`：表示一个客户端连接，维护 fd、用户名、房间、输入 Buffer、输出 Buffer。
- `Buffer`：用户态缓冲区，负责长度协议的编码和解码。
- `ChatService`：业务层，负责登录、房间、群聊、私聊、统计等逻辑。

## 工程重点

1. 网络层与业务层解耦。
2. 每个连接独立维护输入/输出缓冲区。
3. 通过长度协议解决 TCP 粘包和半包。
4. 支持 LT/ET 两种 epoll 触发模式。
5. ET 模式下循环读写直到 EAGAIN，避免事件丢失。
