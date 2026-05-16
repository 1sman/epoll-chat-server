#include "Buffer.h"

#include <arpa/inet.h>
#include <algorithm>
#include <cstring>
#include <stdexcept>

void Buffer::append(const char* data, size_t len) {
    buf_.insert(buf_.end(), data, data + len);
}

void Buffer::append(const std::string& s) { append(s.data(), s.size()); }

void Buffer::consume(size_t n) {
    if (n >= buf_.size()) {
        buf_.clear();
    } else {
        buf_.erase(buf_.begin(), buf_.begin() + static_cast<long>(n));
    }
}

size_t Buffer::size() const { return buf_.size(); }
bool Buffer::empty() const { return buf_.empty(); }
const char* Buffer::data() const { return buf_.data(); }
char* Buffer::writable_data() { return buf_.data(); }

std::string Buffer::take(size_t n) {
    n = std::min(n, buf_.size());
    std::string s(buf_.data(), buf_.data() + n);
    consume(n);
    return s;
}


void Buffer::appendFrame(const std::string& payload) {
    if (payload.size() > UINT32_MAX) throw std::runtime_error("frame too large");
    uint32_t len = htonl(static_cast<uint32_t>(payload.size()));
    append(reinterpret_cast<const char*>(&len), sizeof(len));
    append(payload);
}


bool Buffer::tryPopFrame(std::string& payload, uint32_t maxFrame) {
    if (buf_.size() < 4) return false;
    uint32_t netlen = 0;
    std::memcpy(&netlen, buf_.data(), 4);
    uint32_t len = ntohl(netlen);
    if (len > maxFrame) throw std::runtime_error("frame length exceeds limit");
    if (buf_.size() < 4ULL + len) return false;
    payload.assign(buf_.data() + 4, buf_.data() + 4 + len);
    consume(4ULL + len);
    return true;
}
