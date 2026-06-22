#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace srcon {

// Source RCON packet types.
// See https://developer.valvesoftware.com/wiki/Source_RCON_Protocol
namespace packet_type {
constexpr int32_t kResponseValue = 0;  // server -> client (command output)
constexpr int32_t kExecCommand = 2;    // client -> server (run a command)
constexpr int32_t kAuthResponse = 2;   // server -> client (auth result)
constexpr int32_t kAuth = 3;           // client -> server (authenticate)
}  // namespace packet_type

// A decoded RCON packet (without the wire size prefix).
struct Packet {
    int32_t id = 0;
    int32_t type = 0;
    std::string body;
};

class ProtocolError : public std::runtime_error {
public:
    explicit ProtocolError(const std::string& what) : std::runtime_error(what) {}
};

// Encodes a packet to its full on-the-wire form, including the leading
// little-endian size field. Wire layout:
//   int32 size | int32 id | int32 type | body (ascii) | 0x00 | 0x00
// where `size` counts everything after itself.
std::vector<uint8_t> encode(int32_t id, int32_t type, const std::string& body);

// Decodes the "inner" buffer (everything after the size field, i.e. exactly
// `size` bytes) into a Packet. Throws ProtocolError on a malformed packet.
Packet decode_inner(const std::vector<uint8_t>& inner);

}  // namespace srcon
