#pragma once

#include <cstdint>
#include <string>
#include <vector>

class Buffer {
public:
    void append(const char* data, size_t len);
    void append(const std::string& s);
    void consume(size_t n);
    size_t size() const;
    bool empty() const;
    const char* data() const;
    char* writable_data();
    std::string take(size_t n);

    void appendFrame(const std::string& payload);
    bool tryPopFrame(std::string& payload, uint32_t maxFrame = 64 * 1024);

private:
    std::vector<char> buf_;
};
