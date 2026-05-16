#include "ChatService.h"
#include "Connection.h"

#include <sstream>

void ChatService::onConnect(Connection& c, SendFunc send) {
    c.name = "guest" + std::to_string(c.fd);
    fdToName_[c.fd] = c.name;
    nameToFd_[c.name] = c.fd;
    roomMembers_[c.room].insert(c.fd);
    send(c.fd, "OK welcome " + c.name + " room=" + c.room + " | LOGIN/JOIN/MSG/PRIVATE/ROOMS/USERS/STATS/QUIT");
}

void ChatService::onDisconnect(const Connection& c) {
    roomMembers_[c.room].erase(c.fd);
    nameToFd_.erase(c.name);
    fdToName_.erase(c.fd);
}

void ChatService::onMessage(Connection& c, const std::string& msg, SendFunc send, CloseFunc close) {
    std::istringstream iss(msg);
    std::string cmd;
    iss >> cmd;

    if (cmd == "LOGIN") {
        std::string newName;
        iss >> newName;
        if (newName.empty()) {
            send(c.fd, "ERR usage: LOGIN <name>");
            return;
        }
        if (nameToFd_.count(newName)) {
            send(c.fd, "ERR name already exists");
            return;
        }
        std::string old = c.name;
        nameToFd_.erase(c.name);
        c.name = newName;
        fdToName_[c.fd] = newName;
        nameToFd_[newName] = c.fd;
        send(c.fd, "OK login as " + newName);
        broadcastRoom(c.room, "SYSTEM " + old + " renamed to " + newName, c.fd, send);
    } else if (cmd == "JOIN") {
        std::string room;
        iss >> room;
        if (room.empty()) {
            send(c.fd, "ERR usage: JOIN <room>");
            return;
        }
        joinRoom(c, room, send);
    } else if (cmd == "MSG") {
        std::string text;
        std::getline(iss, text);
        if (!text.empty() && text.front() == ' ') text.erase(0, 1);
        if (text.empty()) {
            send(c.fd, "ERR usage: MSG <text>");
            return;
        }
        broadcastRoom(c.room, "MSG " + c.room + " " + c.name + ": " + text, -1, send);
    } else if (cmd == "PRIVATE") {
        std::string to;
        iss >> to;
        std::string text;
        std::getline(iss, text);
        if (!text.empty() && text.front() == ' ') text.erase(0, 1);
        auto it = nameToFd_.find(to);
        if (it == nameToFd_.end()) {
            send(c.fd, "ERR user not found");
            return;
        }
        send(it->second, "PRIVATE from " + c.name + ": " + text);
        send(c.fd, "OK private sent to " + to);
    } else if (cmd == "ROOMS") {
        send(c.fd, roomsText());
    } else if (cmd == "USERS") {
        send(c.fd, usersText(c.room));
    } else if (cmd == "STATS") {
        send(c.fd, "STATS online=" + std::to_string(fdToName_.size()) + " rooms=" + std::to_string(roomMembers_.size()));
    } else if (cmd == "QUIT") {
        send(c.fd, "BYE");
        close(c.fd);
    } else {
        send(c.fd, "ERR unknown command");
    }
}

void ChatService::joinRoom(Connection& c, const std::string& room, SendFunc send) {
    if (room == c.room) {
        send(c.fd, "OK already in room " + room);
        return;
    }
    roomMembers_[c.room].erase(c.fd);
    if (roomMembers_[c.room].empty()) roomMembers_.erase(c.room);
    std::string oldRoom = c.room;
    c.room = room;
    roomMembers_[room].insert(c.fd);
    send(c.fd, "OK join " + room);
    broadcastRoom(oldRoom, "SYSTEM " + c.name + " left room", c.fd, send);
    broadcastRoom(room, "SYSTEM " + c.name + " joined room", c.fd, send);
}

void ChatService::broadcastRoom(const std::string& room, const std::string& payload, int exceptFd, SendFunc send) {
    auto it = roomMembers_.find(room);
    if (it == roomMembers_.end()) return;
    for (int fd : it->second) {
        if (fd != exceptFd) send(fd, payload);
    }
}

std::string ChatService::roomsText() const {
    std::string out = "ROOMS";
    for (const auto& kv : roomMembers_) out += " " + kv.first + "(" + std::to_string(kv.second.size()) + ")";
    return out;
}

std::string ChatService::usersText(const std::string& room) const {
    std::string out = "USERS " + room;
    auto it = roomMembers_.find(room);
    if (it != roomMembers_.end()) {
        for (int fd : it->second) {
            auto nit = fdToName_.find(fd);
            if (nit != fdToName_.end()) out += " " + nit->second;
        }
    }
    return out;
}
