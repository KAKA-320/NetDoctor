#pragma once

#include <string>

enum class TcpStatus { Connected, Refused, Timeout, InvalidArgument, NetworkError };

struct TcpResult {
    TcpStatus status;
    double elapsedMs;
    int errorCode;  // Native socket error, or zero if no system error occurred.
};

TcpResult checkTcp(const std::string& ipv4, int port, int timeoutMs = 3000);
