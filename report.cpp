#include "report.h"
#include "diagnostics.h"

#include <cstdio>
#include <ctime>
#include <iomanip>
#include <sstream>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <sys/stat.h>
#endif

namespace {
std::FILE* createReportFile(const char* path) {
#ifdef _WIN32
    // Older MSVCRT versions do not support fopen's exclusive "x" mode.
    const int fd = _open(path, _O_WRONLY | _O_CREAT | _O_EXCL | _O_TEXT,
                         _S_IREAD | _S_IWRITE);
    if (fd == -1) return nullptr;

    auto* file = _fdopen(fd, "w");
    if (!file) _close(fd);
    return file;
#else
    return std::fopen(path, "wx");
#endif
}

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

std::string formatReport(const DiagnosticResult& result) {
    std::ostringstream out;
    const auto started = std::chrono::system_clock::to_time_t(result.startedAt);
    out << "NetDoctor v0.1\nTarget: " << result.request.host << "\nStarted: ";
    if (const auto* utc = std::gmtime(&started)) {
        out << std::put_time(utc, "%Y-%m-%dT%H:%M:%SZ");
    } else {
        out << "unavailable";
    }
    out << "\n\n" << std::fixed << std::setprecision(3);

    const auto& dns = result.dnsResult;
    if (dns.error.empty()) {
        out << "[PASS] DNS Resolution (IPv4)\nIPv4: " << dns.ipv4 << '\n';
    } else {
        out << "[FAIL] DNS Resolution (IPv4): " << dns.error << '\n';
    }
    if (dns.elapsed) out << "Resolution time: " << dns.elapsed->count() << " ms\n";

    if (!result.request.port) return out.str();
    if (!result.tcpResult) {
        out << "[SKIP] TCP Connection: DNS resolution failed (port "
            << *result.request.port << ")\n";
        return out.str();
    }
    const auto& tcp = *result.tcpResult;
    out << (tcp.status == TcpStatus::Connected ? "[PASS]" : "[FAIL]")
        << " TCP Connection (port " << *result.request.port << "): " << tcpStatusText(tcp.status);
    if (tcp.errorCode) out << " (" << tcp.errorCode << ')';
    out << '\n';
    if (tcp.status != TcpStatus::Unsupported) {
        out << "Connection time: " << tcp.elapsedMs << " ms\n";
    }
    return out.str();
}

bool saveReport(const std::string& path, const std::string& report) {
    auto* file = createReportFile(path.c_str());
    if (!file) return false;
    const bool written = std::fwrite(report.data(), 1, report.size(), file) == report.size();
    // Closing the stream can reveal a buffered write failure.
    return std::fclose(file) == 0 && written;
}
