// srcon-cli: a small command-line Source RCON client.
//
// Usage:
//   srcon-cli <host:port> [password] [command...]
//
// If [password] is omitted, it is read from the RCON_PASSWORD environment
// variable (preferred — keeps the secret out of your shell history and the
// process list). If [command...] is omitted, the tool drops into an
// interactive prompt; type commands and they are sent to the server, "quit"
// or EOF (Ctrl-D / Ctrl-Z) exits.
//
// Examples:
//   RCON_PASSWORD=secret srcon-cli 127.0.0.1:27015
//   srcon-cli 127.0.0.1:27015 secret status

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>

#include "srcon/rcon.hpp"
#include "srcon/tcp_socket.hpp"

namespace {

int usage(const char* argv0) {
    std::cerr << "usage: " << argv0
              << " <host:port> [password] [command...]\n"
                 "  (password may instead be set via RCON_PASSWORD)\n";
    return 2;
}

bool parse_endpoint(const std::string& s, std::string& host, uint16_t& port) {
    const auto colon = s.rfind(':');
    if (colon == std::string::npos || colon == 0 || colon + 1 >= s.size()) {
        return false;
    }
    host = s.substr(0, colon);
    try {
        const int p = std::stoi(s.substr(colon + 1));
        if (p < 1 || p > 65535) return false;
        port = static_cast<uint16_t>(p);
    } catch (...) {
        return false;
    }
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) return usage(argv[0]);

    std::string host;
    uint16_t port = 0;
    if (!parse_endpoint(argv[1], host, port)) {
        std::cerr << "error: invalid endpoint '" << argv[1] << "'\n";
        return usage(argv[0]);
    }

    // Resolve password: CLI arg 2 if present, else RCON_PASSWORD env var.
    std::string password;
    int cmd_arg_start = 2;
    if (const char* env = std::getenv("RCON_PASSWORD")) {
        password = env;
    }
    if (argc >= 3) {
        // Heuristic: if RCON_PASSWORD is set, treat argv[2..] all as command;
        // otherwise argv[2] is the password.
        if (password.empty()) {
            password = argv[2];
            cmd_arg_start = 3;
        }
    }
    if (password.empty()) {
        std::cerr << "error: no password (pass as argument or set RCON_PASSWORD)\n";
        return usage(argv[0]);
    }

    // Collect any inline command.
    std::string inline_command;
    for (int i = cmd_arg_start; i < argc; ++i) {
        if (!inline_command.empty()) inline_command += ' ';
        inline_command += argv[i];
    }

    try {
        srcon::RconClient rcon(host, port);
        rcon.authenticate(password);

        if (!inline_command.empty()) {
            std::cout << rcon.exec(inline_command);
            if (!inline_command.empty()) std::cout << "\n";
            return 0;
        }

        // Interactive mode.
        std::cerr << "connected to " << host << ":" << port
                  << " — type a command, or 'quit' to exit\n";
        std::string line;
        while (true) {
            std::cout << "rcon> " << std::flush;
            if (!std::getline(std::cin, line)) break;  // EOF
            if (line == "quit" || line == "exit") break;
            if (line.empty()) continue;
            std::cout << rcon.exec(line) << "\n";
        }
    } catch (const srcon::AuthError& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    } catch (const srcon::TimeoutError&) {
        std::cerr << "error: timed out (wrong port, or RCON disabled?)\n";
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
