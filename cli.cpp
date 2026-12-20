#include "cli.h"

#include <charconv>
#include <iomanip>
#include <ostream>
#include <string_view>

namespace {
const char* tcpStatusText(TcpStatus status) {
    switch (status) {
    case TcpStatus::Connected: return "Connected";
    case TcpStatus::Refused: return "Connection refused";
    case TcpStatus::Timeout: return "Timed out";
    case TcpStatus::InvalidArgument: return "Invalid argument";
    case TcpStatus::NetworkError: return "Network error";
    case TcpStatus::Unsupported: return "TCP checks require Windows";
    }
    return "Unknown error";
}
} // namespace

void printHelp(std::ostream& out) {
    out << "Usage: NetDoctor <hostname> [--port <port> [--timeout-ms <ms>]]\n"
        << "       NetDoctor --help\n"
        << "       NetDoctor -h\n"
        << "Without --port, only resolve IPv4. TCP checks require Windows.\n"
        << "Port: 1-65535. TCP timeout: positive milliseconds (default "
        << defaultTcpTimeoutMs << ").\n"
        << "Example: NetDoctor example.com --port 443\n";
}

std::optional<DiagnosticRequest> parseRequest(int argc, char* argv[]) {
    if (argc < 2 || argc % 2 != 0 || argv[1][0] == '-') return std::nullopt;

    DiagnosticRequest request;
    request.host = argv[1];
    bool hasTimeout = false;
    for (int i = 2; i < argc; i += 2) {
        const std::string_view option = argv[i];
        const std::string_view arg = argv[i + 1];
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
    return request;
}

void printDiagnostics(std::ostream& out, const DiagnosticResult& result) {
    const auto& dns = result.dnsResult;
    out << "NetDoctor v0.1\nTarget: " << result.request.host << "\n\n";
    if (dns.error.empty()) {
        out << "[PASS] DNS Resolution (IPv4)\nIPv4: " << dns.ipv4 << '\n';
    } else {
        out << "[FAIL] DNS Resolution (IPv4): " << dns.error << '\n';
    }
    out << std::fixed << std::setprecision(3);
    if (dns.elapsed) out << "Resolution time: " << dns.elapsed->count() << " ms\n";

    if (!result.request.port) return;
    if (!result.tcpResult) {
        out << "[SKIP] TCP Connection: DNS resolution failed\n";
        return;
    }
    const auto& tcp = *result.tcpResult;
    out << (tcp.status == TcpStatus::Connected ? "[PASS]" : "[FAIL]")
        << " TCP Connection (port " << *result.request.port << "): " << tcpStatusText(tcp.status);
    if (tcp.errorCode) out << " (" << tcp.errorCode << ')';
    out << '\n';
    if (tcp.status != TcpStatus::Unsupported) {
        out << "Connection time: " << tcp.elapsedMs << " ms\n";
    }
}
