# LT 与 ET 对比

## LT：水平触发

只要 fd 仍然处于可读或可写状态，epoll_wait 后续还会继续返回该事件。

优点：容错性好，代码更容易写对。

缺点：在某些场景下可能产生重复事件通知。

## ET：边缘触发

只在 fd 状态发生变化时通知一次，例如从不可读变为可读。

优点：减少重复事件通知，更接近高性能网络库写法。

难点：必须配合非阻塞 socket，并且 accept/read/write 都要循环处理直到 EAGAIN。否则可能出现缓冲区还有数据，但 epoll 不再通知，导致连接假死。

## 本项目实现方式

- `--mode=lt`：注册普通 `EPOLLIN/EPOLLOUT`。
- `--mode=et`：在事件中额外加入 `EPOLLET`。
- accept 循环调用到 `EAGAIN`。
- recv 循环读取到 `EAGAIN`。
- send 循环发送到发送完毕或 `EAGAIN`。
