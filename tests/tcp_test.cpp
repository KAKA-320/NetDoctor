#include "tcp.h"
#include "diagnostics.h"

#include <iostream>
#include <string>
#include <winsock2.h>

namespace {
bool check(const std::string& name, TcpResult result, TcpStatus expected, int code) {
    bool ok = result.status == expected && result.errorCode == code && result.elapsedMs >= 0;
    std::cout << name << (ok ? " PASS" : " FAIL") << " elapsed_ms=" << result.elapsedMs
              << " error=" << result.errorCode << '\n';
    return ok;
}

bool testPort(SOCKET server, const std::string& name) {
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    int length = sizeof(address);
    auto* endpoint = reinterpret_cast<sockaddr*>(&address);
    if (bind(server, endpoint, length) || getsockname(server, endpoint, &length)) {
        std::cerr << "Cannot reserve local port: " << WSAGetLastError() << '\n';
        return false;
    }
    int port = ntohs(address.sin_port);
    std::cout << "127.0.0.1:" << port << " ";
    if (name == "dns_connected" || name == "dns_refused") {
        const bool listening = name == "dns_connected";
        if (listening && listen(server, 1)) return false;
        const auto result = runDiagnostics({"127.0.0.1", port, 8000});
        if (!result.dnsResult.error.empty() || result.dnsResult.ipv4 != "127.0.0.1" ||
            !result.tcpResult || result.request.port != port) return false;
        return check(name, *result.tcpResult,
                     listening ? TcpStatus::Connected : TcpStatus::Refused,
                     listening ? 0 : WSAECONNREFUSED);
    }
    if (name == "connected") {
        if (listen(server, 1)) return false;
        return check(name, checkTcp("127.0.0.1", port), TcpStatus::Connected, 0);
    }
    // Keeping the port bound prevents another process from starting a listener.
    if (name == "refused") {
        return check(name, checkTcp("127.0.0.1", port, 8000),
                     TcpStatus::Refused, WSAECONNREFUSED);
    }
    if (name == "short_wait") {
        auto result = checkTcp("127.0.0.1", port, 1);
        // Some Windows configurations reject immediately, before the deadline.
        if (result.status == TcpStatus::Refused) {
            return check("immediate_refusal", result, TcpStatus::Refused, WSAECONNREFUSED);
        }
        return check(name, result, TcpStatus::Timeout, 0) && result.elapsedMs < 1000;
    }
    return false;
}
}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const std::string name = argv[1];
    const auto invalid = TcpStatus::InvalidArgument;
    if (name == "bad_ip") return !check(name, checkTcp("localhost", 80), invalid, 0);
    if (name == "zero_port") return !check(name, checkTcp("127.0.0.1", 0), invalid, 0);
    if (name == "high_port") return !check(name, checkTcp("127.0.0.1", 65536), invalid, 0);
    if (name == "bad_timeout") return !check(name, checkTcp("127.0.0.1", 80, 0), invalid, 0);
    if (name == "empty_ip") return !check(name, checkTcp("", 80), invalid, 0);
    if (name == "invalid_ipv4") return !check(name, checkTcp("999.999.999.999", 80), invalid, 0);
    if (name == "negative_timeout") return !check(name, checkTcp("127.0.0.1", 80, -1000), invalid, 0);

    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data)) return 2;
    SOCKET server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    bool ok = server != INVALID_SOCKET && testPort(server, name);
    if (server != INVALID_SOCKET) closesocket(server);
    WSACleanup();
    return ok ? 0 : 1;
}
