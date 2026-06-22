#pragma once

#include <chrono>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>

namespace srcon {

class TcpSocket;

class AuthError : public std::runtime_error {
public:
    AuthError() : std::runtime_error("RCON authentication failed (bad password)") {}
};

// A synchronous Source RCON client.
//
// Usage:
//   srcon::RconClient rcon("127.0.0.1", 27015);
//   rcon.authenticate("my_rcon_password");
//   std::string out = rcon.exec("status");
//
// The client handles the auth handshake (including the quirk where the server
// emits an empty SERVERDATA_RESPONSE_VALUE before the auth result) and
// reassembles multi-packet command responses.
class RconClient {
public:
    RconClient(const std::string& host, uint16_t port,
               std::chrono::milliseconds timeout = std::chrono::milliseconds(5000));
    ~RconClient();

    RconClient(const RconClient&) = delete;
    RconClient& operator=(const RconClient&) = delete;

    // Authenticates with the given password. Throws AuthError on rejection.
    void authenticate(const std::string& password);

    // Runs a console command and returns the server's combined text output.
    std::string exec(const std::string& command);

private:
    std::unique_ptr<TcpSocket> sock_;
    int32_t next_id_ = 1;
};

}  // namespace srcon
