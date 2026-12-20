#include "diagnostics.h"
#include "report.h"

#include <iostream>

int main() {
    DiagnosticResult sample{};
    sample.request = {"localhost", 8080, 3000};
    sample.startedAt = std::chrono::system_clock::from_time_t(946684800);
    sample.dnsResult.ipv4 = "127.0.0.1";
    sample.dnsResult.elapsed = std::chrono::milliseconds{0};
    sample.tcpResult = TcpResult{TcpStatus::Connected, 0.125, 0};
    const auto connected = formatReport(sample);
    if (connected.find("Started: 2000-01-01T00:00:00Z") == std::string::npos ||
        connected.find("Resolution time: 0.000 ms") == std::string::npos ||
        connected.find("[PASS] TCP Connection (port 8080): Connected") == std::string::npos ||
        connected.find("Connection time: 0.125 ms") == std::string::npos) {
        std::cerr << "Incorrect timestamp or timing:\n" << connected;
        return 1;
    }

    sample.tcpResult = TcpResult{TcpStatus::Timeout, 3000.5, 0};
    const auto timeout = formatReport(sample);
    if (timeout.find("[FAIL] TCP Connection (port 8080): Timed out") == std::string::npos ||
        timeout.find("Connection time: 3000.500 ms") == std::string::npos) {
        std::cerr << "Incorrect timeout report:\n" << timeout;
        return 1;
    }

    sample.tcpResult = TcpResult{TcpStatus::Refused, 2.0, 10061};
    const auto refused = formatReport(sample);
    if (refused.find("Connection refused (10061)") == std::string::npos) {
        std::cerr << "Missing refusal reason or code:\n" << refused;
        return 1;
    }

    sample.tcpResult = TcpResult{TcpStatus::Unsupported, 0, 0};
    const auto unsupported = formatReport(sample);
    if (unsupported.find("[FAIL] TCP") == std::string::npos ||
        unsupported.find("Connection time:") != std::string::npos) {
        std::cerr << "Unsupported check cannot have a measured duration:\n" << unsupported;
        return 1;
    }
}
