#pragma once

#include "ChatService.h"
#include "Connection.h"
#include "Epoller.h"

#include <cstdint>
#include <memory>
#include <unordered_map>

class TcpServer {
public:
    TcpServer(uint16_t port, bool edgeTriggered);
    ~TcpServer();
    void run();

private:
    void acceptLoop();
    void onRead(int fd);
    void onWrite(int fd);
    void onEvent(int fd, uint32_t events);
    void sendFrame(int fd, const std::string& msg);
    void closeLater(int fd);
    void closeNow(int fd);
    void updateEvents(int fd);

private:
    uint16_t port_;
    int listenfd_{-1};
    bool et_{false};
    Epoller epoller_;
    ChatService chat_;
    std::unordered_map<int, std::unique_ptr<Connection>> conns_;
};
