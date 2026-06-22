// Dependency-free tests for the RCON packet codec.
// Run via CTest: `ctest --test-dir build` after building.

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "srcon/packet.hpp"

namespace {

int failures = 0;

#define CHECK(cond)                                                      \
    do {                                                                 \
        if (!(cond)) {                                                   \
            std::cerr << "FAIL: " << #cond << " (line " << __LINE__      \
                      << ")\n";                                          \
            ++failures;                                                  \
        }                                                                \
    } while (0)

// Strip the 4-byte size prefix so we can feed the rest to decode_inner.
std::vector<uint8_t> inner_of(const std::vector<uint8_t>& full) {
    return std::vector<uint8_t>(full.begin() + 4, full.end());
}

void test_size_field() {
    // Empty body: size = id(4) + type(4) + 2 nulls = 10.
    const auto full = srcon::encode(1, srcon::packet_type::kAuth, "");
    CHECK(full.size() == 14);  // 4 (size) + 10
    CHECK(full[0] == 10 && full[1] == 0 && full[2] == 0 && full[3] == 0);
}

void test_roundtrip_command() {
    const auto full = srcon::encode(42, srcon::packet_type::kExecCommand, "status");
    const srcon::Packet p = srcon::decode_inner(inner_of(full));
    CHECK(p.id == 42);
    CHECK(p.type == srcon::packet_type::kExecCommand);
    CHECK(p.body == "status");
}

void test_roundtrip_auth_failure_id() {
    // The server signals auth failure with id == -1.
    const auto full = srcon::encode(-1, srcon::packet_type::kAuthResponse, "");
    const srcon::Packet p = srcon::decode_inner(inner_of(full));
    CHECK(p.id == -1);
    CHECK(p.body.empty());
}

void test_decode_rejects_short_packet() {
    std::vector<uint8_t> tiny = {0x00, 0x00, 0x00};  // < 10 bytes
    bool threw = false;
    try {
        srcon::decode_inner(tiny);
    } catch (const srcon::ProtocolError&) {
        threw = true;
    }
    CHECK(threw);
}

void test_body_with_embedded_text() {
    const std::string body = "say hello world";
    const auto full = srcon::encode(7, srcon::packet_type::kExecCommand, body);
    const srcon::Packet p = srcon::decode_inner(inner_of(full));
    CHECK(p.body == body);
    CHECK(p.body.size() == body.size());  // trailing nulls not counted in body
}

}  // namespace

int main() {
    test_size_field();
    test_roundtrip_command();
    test_roundtrip_auth_failure_id();
    test_decode_rejects_short_packet();
    test_body_with_embedded_text();

    if (failures == 0) {
        std::cout << "all tests passed\n";
        return 0;
    }
    std::cerr << failures << " test(s) failed\n";
    return 1;
}
