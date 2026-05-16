#include "Buffer.h"
#include "NetUtil.h"

#include <sys/select.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <iostream>
#include <string>

static bool sendFrame(int fd, const std::string& payload) {
    Buffer b;
    b.appendFrame(payload);
    while (!b.empty()) {
        ssize_t n = ::send(fd, b.data(), b.size(), MSG_NOSIGNAL);
        if (n > 0) b.consume(static_cast<size_t>(n));
        else if (n < 0 && errno == EINTR) continue;
        else return false;
    }
    return true;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: " << argv[0] << " <server-ip> <port>\n";
        return 1;
    }
    try {
        int fd = net::connect_to_server(argv[1], static_cast<uint16_t>(std::stoi(argv[2])));
        std::cout << "Connected. Commands: LOGIN <name>, JOIN <room>, MSG <text>, PRIVATE <user> <text>, ROOMS, USERS, STATS, QUIT\n";
        Buffer input;
        bool stdin_open = true;
        char buf[8192];
        while (true) {
            fd_set rfds;
            FD_ZERO(&rfds);
            FD_SET(fd, &rfds);
            int maxfd = fd;
            if (stdin_open) {
                FD_SET(STDIN_FILENO, &rfds);
                if (STDIN_FILENO > maxfd) maxfd = STDIN_FILENO;
            }
            int n = ::select(maxfd + 1, &rfds, nullptr, nullptr, nullptr);
            if (n < 0) {
                if (errno == EINTR) continue;
                break;
            }
            if (stdin_open && FD_ISSET(STDIN_FILENO, &rfds)) {
                std::string line;
                if (!std::getline(std::cin, line)) {
                    stdin_open = false;
                } else {
                    sendFrame(fd, line);
                    if (line == "QUIT") stdin_open = false;
                }
            }
            if (FD_ISSET(fd, &rfds)) {
                ssize_t rn = ::recv(fd, buf, sizeof(buf), 0);
                if (rn <= 0) break;
                input.append(buf, static_cast<size_t>(rn));
                std::string frame;
                int count = 0;
                while (count < 10 && input.tryPopFrame(frame)) {
                    std::cout << frame << "\n";
                    count++;
                }
            }
        }
        ::close(fd);
    } catch (const std::exception& e) {
        std::cerr << "fatal: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
