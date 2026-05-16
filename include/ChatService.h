#pragma once

#include <functional>
#include <string>
#include <unordered_map>
#include <unordered_set>

class Connection;

class ChatService {
public:
    using SendFunc = std::function<void(int, const std::string&)>;
    using CloseFunc = std::function<void(int)>;

    void onConnect(Connection& c, SendFunc send);
    void onDisconnect(const Connection& c);
    void onMessage(Connection& c, const std::string& msg, SendFunc send, CloseFunc close);
    size_t onlineCount() const { return fdToName_.size(); }

private:
    void joinRoom(Connection& c, const std::string& room, SendFunc send);
    void broadcastRoom(const std::string& room, const std::string& payload, int exceptFd, SendFunc send);
    std::string roomsText() const;
    std::string usersText(const std::string& room) const;

private:
    std::unordered_map<int, std::string> fdToName_;
    std::unordered_map<std::string, int> nameToFd_;
    std::unordered_map<std::string, std::unordered_set<int>> roomMembers_;
};
