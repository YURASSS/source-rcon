#include "srcon/packet.hpp"

namespace srcon {

namespace {

void put_i32(std::vector<uint8_t>& out, int32_t v) {
    const auto u = static_cast<uint32_t>(v);
    out.push_back(static_cast<uint8_t>(u & 0xFF));
    out.push_back(static_cast<uint8_t>((u >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((u >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((u >> 24) & 0xFF));
}

int32_t get_i32(const std::vector<uint8_t>& buf, std::size_t offset) {
    const uint32_t u = static_cast<uint32_t>(buf[offset]) |
                       (static_cast<uint32_t>(buf[offset + 1]) << 8) |
                       (static_cast<uint32_t>(buf[offset + 2]) << 16) |
                       (static_cast<uint32_t>(buf[offset + 3]) << 24);
    return static_cast<int32_t>(u);
}

}  // namespace

std::vector<uint8_t> encode(int32_t id, int32_t type, const std::string& body) {
    // size = id(4) + type(4) + body + null-terminator(1) + empty-string(1)
    const int32_t size = static_cast<int32_t>(4 + 4 + body.size() + 2);

    std::vector<uint8_t> out;
    out.reserve(4 + static_cast<std::size_t>(size));
    put_i32(out, size);
    put_i32(out, id);
    put_i32(out, type);
    out.insert(out.end(), body.begin(), body.end());
    out.push_back(0x00);  // body null terminator
    out.push_back(0x00);  // trailing empty string
    return out;
}

Packet decode_inner(const std::vector<uint8_t>& inner) {
    // Minimum: id(4) + type(4) + two null bytes.
    if (inner.size() < 10) {
        throw ProtocolError("packet too short (" +
                            std::to_string(inner.size()) + " bytes)");
    }
    Packet p;
    p.id = get_i32(inner, 0);
    p.type = get_i32(inner, 4);
    // Body runs from offset 8 up to the two trailing null bytes.
    const std::size_t body_len = inner.size() - 8 - 2;
    p.body.assign(reinterpret_cast<const char*>(inner.data() + 8), body_len);
    return p;
}

}  // namespace srcon
