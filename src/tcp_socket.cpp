#include "srcon/tcp_socket.hpp"

#include <cstring>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
using socket_t = SOCKET;
#else
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
using socket_t = int;
constexpr socket_t INVALID_SOCKET = -1;
#endif

namespace srcon {

namespace {

#ifdef _WIN32
struct WinsockInit {
    WinsockInit() {
        WSADATA d;
        if (WSAStartup(MAKEWORD(2, 2), &d) != 0) {
            throw SocketError("WSAStartup failed");
        }
    }
    ~WinsockInit() { WSACleanup(); }
};
const WinsockInit g_winsock_init;
#endif

void close_socket(socket_t s) {
    if (s == INVALID_SOCKET) return;
#ifdef _WIN32
    closesocket(s);
#else
    ::close(s);
#endif
}

bool wait_readable(socket_t s, std::chrono::milliseconds timeout) {
    fd_set set;
    FD_ZERO(&set);
    FD_SET(s, &set);
    timeval tv{};
    tv.tv_sec = static_cast<long>(timeout.count() / 1000);
    tv.tv_usec = static_cast<long>((timeout.count() % 1000) * 1000);
    const int ready = select(static_cast<int>(s) + 1, &set, nullptr, nullptr, &tv);
    if (ready < 0) throw SocketError("select() failed");
    return ready > 0;
}

}  // namespace

TcpSocket::TcpSocket(const std::string& host, uint16_t port,
                     std::chrono::milliseconds timeout)
    : timeout_(timeout) {
    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    addrinfo* result = nullptr;
    const std::string port_str = std::to_string(port);
    if (getaddrinfo(host.c_str(), port_str.c_str(), &hints, &result) != 0 ||
        result == nullptr) {
        throw SocketError("could not resolve host: " + host);
    }

    socket_t s = INVALID_SOCKET;
    for (addrinfo* ai = result; ai != nullptr; ai = ai->ai_next) {
        s = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
        if (s == INVALID_SOCKET) continue;
        if (connect(s, ai->ai_addr, static_cast<int>(ai->ai_addrlen)) == 0) {
            break;  // connected
        }
        close_socket(s);
        s = INVALID_SOCKET;
    }
    freeaddrinfo(result);

    if (s == INVALID_SOCKET) {
        throw SocketError("could not connect to " + host + ":" + port_str);
    }
    fd_ = static_cast<decltype(fd_)>(s);
}

TcpSocket::~TcpSocket() { close_socket(static_cast<socket_t>(fd_)); }

void TcpSocket::send_all(const std::vector<uint8_t>& data) {
    const auto s = static_cast<socket_t>(fd_);
    std::size_t sent = 0;
    while (sent < data.size()) {
        const auto n = ::send(s, reinterpret_cast<const char*>(data.data() + sent),
                              static_cast<int>(data.size() - sent), 0);
        if (n <= 0) throw SocketError("send() failed");
        sent += static_cast<std::size_t>(n);
    }
}

std::size_t TcpSocket::recv_some(uint8_t* dst, std::size_t n) {
    const auto s = static_cast<socket_t>(fd_);
    if (!wait_readable(s, timeout_)) throw TimeoutError();
    const auto got = ::recv(s, reinterpret_cast<char*>(dst), static_cast<int>(n), 0);
    if (got == 0) throw SocketError("connection closed by peer");
    if (got < 0) throw SocketError("recv() failed");
    return static_cast<std::size_t>(got);
}

std::vector<uint8_t> TcpSocket::recv_exact(std::size_t n) {
    std::vector<uint8_t> buf(n);
    std::size_t total = 0;
    while (total < n) {
        total += recv_some(buf.data() + total, n - total);
    }
    return buf;
}

bool TcpSocket::readable(std::chrono::milliseconds wait) {
    return wait_readable(static_cast<socket_t>(fd_), wait);
}

}  // namespace srcon
