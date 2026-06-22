# source-rcon

A small, dependency-free **C++17 library and CLI** that speaks the
[Source RCON protocol](https://developer.valvesoftware.com/wiki/Source_RCON_Protocol)
— the TCP protocol used to remotely administer Source / CS2 dedicated servers
(`status`, `changelevel`, `mp_*` cvars, kicks, etc.).

```
$ srcon-cli 127.0.0.1:27015 secret status
hostname: My CS2 Server
version : 1.40.1.1
map     : de_dust2
players : 12 humans, 0 bots (20 max)
...
```

## Why this exists

RCON is a compact, framed binary protocol over a single TCP stream, with two
details that make it more than a toy: an authentication handshake, and
multi-packet responses with no length header. I built this to implement both
correctly — the same kind of stateful, framed-protocol work I do professionally
with industrial field protocols (Modbus, OPC UA), here pointed at game-server
administration.

## Features

- Full auth handshake, including the server's leading empty
  `SERVERDATA_RESPONSE_VALUE` quirk and the `id == -1` failure signal
- Correct **multi-packet response reassembly** via the end-of-stream marker
  technique (no guessing, no fixed timeouts)
- One-shot and interactive CLI modes
- Reads the password from `RCON_PASSWORD` so it never has to appear in your
  shell history or the process list
- Cross-platform: Winsock on Windows, POSIX sockets elsewhere
- Zero external dependencies; bounds/sanity-checked packet parsing
- Unit-tested packet codec, CI on Linux / Windows / macOS

## Build

Requires CMake ≥ 3.16 and a C++17 compiler (GCC, Clang, or MSVC).

```bash
cmake -B build
cmake --build build
ctest --test-dir build            # run the unit tests
./build/srcon-cli <host:port> [password] [command...]
```

## CLI usage

```bash
# One-shot command (password from env — recommended):
RCON_PASSWORD=secret srcon-cli 127.0.0.1:27015 status

# One-shot with password as an argument:
srcon-cli 127.0.0.1:27015 secret "say hello"

# Interactive prompt:
RCON_PASSWORD=secret srcon-cli 127.0.0.1:27015
rcon> status
rcon> changelevel de_inferno
rcon> quit
```

## Library usage

```cpp
#include <srcon/rcon.hpp>
#include <iostream>

int main() {
    srcon::RconClient rcon("127.0.0.1", 27015);
    rcon.authenticate("secret");
    std::cout << rcon.exec("status") << "\n";
}
```

Link against the `srcon` target:

```cmake
add_subdirectory(source-rcon)
target_link_libraries(your_app PRIVATE srcon)
```

## Protocol notes

A packet is little-endian: `int32 size | int32 id | int32 type | body | 0x00 0x00`,
where `size` counts everything after itself.

- **Auth.** Send `SERVERDATA_AUTH` (type 3) with the password. The server
  replies with an empty `SERVERDATA_RESPONSE_VALUE`, then a
  `SERVERDATA_AUTH_RESPONSE` (type 2). An `id` of `-1` means the password was
  rejected.
- **Commands & multi-packet replies.** A single command's output can span
  several `SERVERDATA_RESPONSE_VALUE` packets, and the protocol gives no count.
  This client sends the command, then an empty `RESPONSE_VALUE` marker packet
  with a distinct id. Since the server answers requests in order, the marker's
  echo reliably signals the end of the command's output.

## Security note

RCON traffic is **unencrypted**. Only use it over a trusted network or a tunnel
(SSH/VPN), and prefer `RCON_PASSWORD` over passing the password on the command
line.

## License

MIT — see [LICENSE](LICENSE).
