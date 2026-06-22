#pragma once

#include <chrono>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace srcon {

class SocketError : public std::runtime_error {
public:
    explicit SocketError(const std::string& what) : std::runtime_error(what) {}
};

class TimeoutError : public std::runtime_error {
public:
    TimeoutError() : std::runtime_error("socket operation timed out") {}
};

// Cross-platform (Winsock / POSIX) blocking TCP client socket with timeouts.
// RCON runs over a single TCP connection, so this is a thin stream wrapper.
class TcpSocket {
public:
    TcpSocket(const std::string& host, uint16_t port,
              std::chrono::milliseconds timeout);
    ~TcpSocket();

    TcpSocket(const TcpSocket&) = delete;
    TcpSocket& operator=(const TcpSocket&) = delete;

    void send_all(const std::vector<uint8_t>& data);

    // Reads exactly n bytes, looping over the TCP stream. Throws TimeoutError
    // if no progress is made within the timeout, SocketError on EOF/failure.
    std::vector<uint8_t> recv_exact(std::size_t n);

    // True if at least one byte is readable within `wait`. Used to drain the
    // optional trailing mirror packet without blocking for the full timeout.
    bool readable(std::chrono::milliseconds wait);

private:
    std::size_t recv_some(uint8_t* dst, std::size_t n);

#ifdef _WIN32
    unsigned long long fd_;  // SOCKET
#else
    int fd_ = -1;
#endif
    std::chrono::milliseconds timeout_;
};

}  // namespace srcon
