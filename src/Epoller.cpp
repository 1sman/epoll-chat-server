#include "Epoller.h"

#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <stdexcept>

Epoller::Epoller(bool edgeTriggered) : et_(edgeTriggered) {
    epfd_ = ::epoll_create1(EPOLL_CLOEXEC);
    if (epfd_ < 0) throw std::runtime_error("epoll_create1: " + std::string(std::strerror(errno)));
}

Epoller::~Epoller() {
    if (epfd_ >= 0) ::close(epfd_);
}

uint32_t Epoller::normalize(uint32_t events) const {
    events |= EPOLLRDHUP;
    if (et_) events |= EPOLLET;
    return events;
}

void Epoller::add(int fd, uint32_t events) {
    epoll_event ev{};
    ev.data.fd = fd;
    ev.events = normalize(events);
    if (::epoll_ctl(epfd_, EPOLL_CTL_ADD, fd, &ev) < 0) {
        throw std::runtime_error("epoll_ctl ADD: " + std::string(std::strerror(errno)));
    }
}

void Epoller::mod(int fd, uint32_t events) {
    epoll_event ev{};
    ev.data.fd = fd;
    ev.events = normalize(events);
    if (::epoll_ctl(epfd_, EPOLL_CTL_MOD, fd, &ev) < 0) {
        throw std::runtime_error("epoll_ctl MOD: " + std::string(std::strerror(errno)));
    }
}

void Epoller::del(int fd) {
    ::epoll_ctl(epfd_, EPOLL_CTL_DEL, fd, nullptr);
}

int Epoller::wait(std::vector<epoll_event>& events, int timeoutMs) {
    return ::epoll_wait(epfd_, events.data(), static_cast<int>(events.size()), timeoutMs);
}
