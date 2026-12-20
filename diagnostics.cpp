#include "diagnostics.h"

DiagnosticResult runDiagnostics(const DiagnosticRequest& request) {
    DiagnosticResult result{request, std::chrono::system_clock::now(),
                            dns::resolve(request.host), std::nullopt};
    if (request.port && result.dnsResult.error.empty()) {
#ifdef _WIN32
        result.tcpResult = checkTcp(result.dnsResult.ipv4, *request.port, request.timeoutMs);
#else
        result.tcpResult = TcpResult{TcpStatus::Unsupported, 0, 0};
#endif
    }
    return result;
}
