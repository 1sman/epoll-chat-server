#include "TcpServer.h"
#include "NetUtil.h"

#include <sys/epoll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <vector>

TcpServer::TcpServer(uint16_t port, bool edgeTriggered)
    : port_(port), et_(edgeTriggered), epoller_(edgeTriggered) {
    net::ignore_sigpipe();
    listenfd_ = net::create_listen_fd(port_);
    epoller_.add(listenfd_, EPOLLIN);
}

TcpServer::~TcpServer() {
    if (listenfd_ >= 0) ::close(listenfd_);
}

void TcpServer::run() {
    std::cout << "[engineered-chat] listen on 0.0.0.0:" << port_
              << " mode=" << (et_ ? "ET" : "LT") << " non-blocking\n";
    std::vector<epoll_event> events(2048);
    while (true) {
        int n = epoller_.wait(events, -1);
        if (n < 0) {
            if (errno == EINTR) continue;
            throw std::runtime_error("epoll_wait: " + std::string(std::strerror(errno)));
        }
        for (int i = 0; i < n; ++i) {
            int fd = events[i].data.fd;
            if (fd == listenfd_) {
                acceptLoop();
            } else {
                onEvent(fd, events[i].events);
            }
        }
    }
}

void TcpServer::acceptLoop() {
    while (true) {
        sockaddr_in peer{};
        socklen_t len = sizeof(peer);
        int fd = ::accept4(listenfd_, reinterpret_cast<sockaddr*>(&peer), &len, SOCK_NONBLOCK | SOCK_CLOEXEC);
        if (fd < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) break;
            if (errno == EINTR) continue;
            std::cerr << "accept: " << std::strerror(errno) << "\n";
            break;
        }
        net::set_tcp_nodelay(fd);
        auto conn = std::make_unique<Connection>();
        conn->fd = fd;
        conns_[fd] = std::move(conn);
        epoller_.add(fd, EPOLLIN);
        chat_.onConnect(*conns_[fd], [this](int to, const std::string& msg) { sendFrame(to, msg); });
        updateEvents(fd);
        std::cout << "fd=" << fd << " connected\n";
    }
}

void TcpServer::onEvent(int fd, uint32_t events) {
    if (!conns_.count(fd)) return;
    if (events & (EPOLLERR | EPOLLHUP | EPOLLRDHUP)) {
        closeNow(fd);
        return;
    }
    if (events & EPOLLIN) onRead(fd);
    if (conns_.count(fd) && (events & EPOLLOUT)) onWrite(fd);
}

void TcpServer::onRead(int fd) {
    auto it = conns_.find(fd);
    if (it == conns_.end()) return;
    Connection& c = *it->second;
    char buf[8192];
    while (true) {
        ssize_t n = ::recv(fd, buf, sizeof(buf), 0);
        if (n > 0) {
            c.input.append(buf, static_cast<size_t>(n));
            try {
                std::string frame;
                while (c.input.tryPopFrame(frame)) {
                    chat_.onMessage(c, frame,
                        [this](int to, const std::string& msg) { sendFrame(to, msg); },
                        [this](int to) { closeLater(to); });
                    if (!conns_.count(fd)) return;
                }
            } catch (const std::exception& e) {
                sendFrame(fd, std::string("ERR ") + e.what());
                closeLater(fd);
                break;
            }
        } else if (n == 0) {
            closeNow(fd);
            return;
        } else {
            if (errno == EAGAIN || errno == EWOULDBLOCK) break;
            if (errno == EINTR) continue;
            closeNow(fd);
            return;
        }
    }
    if (conns_.count(fd)) updateEvents(fd);
}

void TcpServer::onWrite(int fd) {
    auto it = conns_.find(fd);
    if (it == conns_.end()) return;
    Connection& c = *it->second;
    while (!c.output.empty()) {
        ssize_t n = ::send(fd, c.output.data(), c.output.size(), MSG_NOSIGNAL);
        if (n > 0) {
            c.output.consume(static_cast<size_t>(n));
        } else if (n < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) break;
            if (errno == EINTR) continue;
            closeNow(fd);
            return;
        } else {
            break;
        }
    }
    if (!conns_.count(fd)) return;
    if (c.closing && c.output.empty()) {
        closeNow(fd);
        return;
    }
    updateEvents(fd);
}

void TcpServer::sendFrame(int fd, const std::string& msg) {
    auto it = conns_.find(fd);
    if (it == conns_.end()) return;
    it->second->output.appendFrame(msg);
    updateEvents(fd);
}

void TcpServer::closeLater(int fd) {
    auto it = conns_.find(fd);
    if (it == conns_.end()) return;
    it->second->closing = true;
    updateEvents(fd);
}

void TcpServer::closeNow(int fd) {
    auto it = conns_.find(fd);
    if (it == conns_.end()) return;
    chat_.onDisconnect(*it->second);
    epoller_.del(fd);
    ::close(fd);
    conns_.erase(it);
    std::cout << "fd=" << fd << " closed\n";
}

void TcpServer::updateEvents(int fd) {
    auto it = conns_.find(fd);
    if (it == conns_.end()) return;
    uint32_t ev = EPOLLIN;
    if (!it->second->output.empty()) ev |= EPOLLOUT;
    epoller_.mod(fd, ev);
}
