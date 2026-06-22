#include "srcon/rcon.hpp"

#include <vector>

#include "srcon/packet.hpp"
#include "srcon/tcp_socket.hpp"

namespace srcon {

namespace {

// Reads one full packet off the wire: a 4-byte little-endian size field
// followed by that many bytes, decoded into a Packet.
Packet read_packet(TcpSocket& sock) {
    const std::vector<uint8_t> size_bytes = sock.recv_exact(4);
    const uint32_t size =
        static_cast<uint32_t>(size_bytes[0]) |
        (static_cast<uint32_t>(size_bytes[1]) << 8) |
        (static_cast<uint32_t>(size_bytes[2]) << 16) |
        (static_cast<uint32_t>(size_bytes[3]) << 24);

    // Sanity bound: a valid RCON packet is small (server cap is ~4 KiB body).
    if (size < 10 || size > 65536) {
        throw ProtocolError("implausible packet size: " + std::to_string(size));
    }
    const std::vector<uint8_t> inner = sock.recv_exact(size);
    return decode_inner(inner);
}

}  // namespace

RconClient::RconClient(const std::string& host, uint16_t port,
                       std::chrono::milliseconds timeout)
    : sock_(std::make_unique<TcpSocket>(host, port, timeout)) {}

RconClient::~RconClient() = default;

void RconClient::authenticate(const std::string& password) {
    const int32_t auth_id = next_id_++;
    sock_->send_all(encode(auth_id, packet_type::kAuth, password));

    // The server replies with an (often empty) SERVERDATA_RESPONSE_VALUE first,
    // then the SERVERDATA_AUTH_RESPONSE. Read until we get the auth response.
    while (true) {
        const Packet p = read_packet(*sock_);
        if (p.type == packet_type::kAuthResponse) {
            // id == -1 means authentication was rejected.
            if (p.id == -1 || p.id != auth_id) throw AuthError();
            return;
        }
        // Otherwise it's the leading empty RESPONSE_VALUE; ignore and continue.
    }
}

std::string RconClient::exec(const std::string& command) {
    const int32_t cmd_id = next_id_++;
    const int32_t term_id = next_id_++;

    // Send the command, then an empty RESPONSE_VALUE as an end-of-stream marker.
    // The server processes requests in order, so once we see a packet echoing
    // `term_id` we know every preceding RESPONSE_VALUE belonged to the command.
    sock_->send_all(encode(cmd_id, packet_type::kExecCommand, command));
    sock_->send_all(encode(term_id, packet_type::kResponseValue, ""));

    std::string output;
    while (true) {
        const Packet p = read_packet(*sock_);
        if (p.id == term_id) {
            // Some servers follow the marker with a second mirror packet
            // (body "\x00\x01\x00\x00"). Drain it if it arrives promptly.
            if (sock_->readable(std::chrono::milliseconds(50))) {
                read_packet(*sock_);
            }
            break;
        }
        output += p.body;
    }
    return output;
}

}  // namespace srcon
