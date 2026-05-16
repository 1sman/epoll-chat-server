#pragma once

#include <sys/epoll.h>

#include <string>
#include <vector>

class Epoller {
public:
    explicit Epoller(bool edgeTriggered);
    ~Epoller();

    Epoller(const Epoller&) = delete;
    Epoller& operator=(const Epoller&) = delete;

    void add(int fd, uint32_t events);
    void mod(int fd, uint32_t events);
    void del(int fd);
    int wait(std::vector<epoll_event>& events, int timeoutMs);
    uint32_t normalize(uint32_t events) const;
    bool edgeTriggered() const { return et_; }

private:
    int epfd_{-1};
    bool et_{false};
};
