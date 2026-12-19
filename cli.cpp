#include "cli.h"

#include <charconv>
#include <ostream>
#include <string_view>

void printHelp(std::ostream& out) {
    out << "Usage: NetDoctor <hostname> [--port <port> [--timeout-ms <ms>]] [--output <file>]\n"
        << "       NetDoctor --help\n"
        << "       NetDoctor -h\n"
        << "Without --port, only resolve IPv4. TCP checks require Windows.\n"
        << "Port: 1-65535. TCP timeout: positive milliseconds (default "
        << defaultTcpTimeoutMs << ").\n"
        << "Use --output to save a text report to a new file, even if a check fails.\n"
        << "Example: NetDoctor example.com --port 443 --output report.txt\n";
}

std::optional<CliOptions> parseOptions(int argc, char* argv[]) {
    if (argc < 2 || argc % 2 != 0 || argv[1][0] == '-') return std::nullopt;

    CliOptions options;
    auto& request = options.request;
    request.host = argv[1];
    if (request.host.find_first_of(" \t\r\n\v\f") != std::string::npos) return std::nullopt;
    bool hasTimeout = false;
    for (int i = 2; i < argc; i += 2) {
        const std::string_view option = argv[i];
        const std::string_view arg = argv[i + 1];
        if (option == "--output") {
            if (options.outputPath || arg.empty() || arg.front() == '-') return std::nullopt;
            options.outputPath = argv[i + 1];
            continue;
        }
        const auto end = arg.data() + arg.size();
        int value = 0;
        const auto parsed = std::from_chars(arg.data(), end, value);
        if (parsed.ec != std::errc{} || parsed.ptr != end || value <= 0) return std::nullopt;

        if (option == "--port" && !request.port && value <= 65535) {
            request.port = value;
        } else if (option == "--timeout-ms" && !hasTimeout) {
            request.timeoutMs = value;
            hasTimeout = true;
        } else {
            return std::nullopt;
        }
    }
    if (hasTimeout && !request.port) return std::nullopt;
    return options;
}
