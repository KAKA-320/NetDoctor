#pragma once

#include <string>

enum class TcpStatus { Connected, Refused, Timeout, InvalidArgument, NetworkError, Unsupported };

struct TcpResult {
    TcpStatus status;
    double elapsedMs;
    int errorCode;  // Native socket error, or zero if no system error occurred.
};

inline constexpr int defaultTcpTimeoutMs = 3000;

TcpResult checkTcp(const std::string& ipv4, int port, int timeoutMs = defaultTcpTimeoutMs);
