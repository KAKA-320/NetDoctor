#pragma once

#include "dns.h"
#include "tcp.h"

#include <chrono>
#include <optional>
#include <string>

struct DiagnosticRequest {
    std::string host;
    std::optional<int> port;
    int timeoutMs = defaultTcpTimeoutMs;
};

// Report generation can reuse this snapshot without performing any network I/O.
struct DiagnosticResult {
    DiagnosticRequest request;
    std::chrono::system_clock::time_point startedAt;
    dns::Result dnsResult;
    // Empty when no port was requested or DNS failed.
    std::optional<TcpResult> tcpResult;
};

DiagnosticResult runDiagnostics(const DiagnosticRequest& request);
