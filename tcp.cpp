#include "tcp.h"

#include <chrono>
#include <winsock2.h>
#include <ws2tcpip.h>

namespace {
struct WinsockSession {
    WSADATA data{};
    int error = WSAStartup(MAKEWORD(2, 2), &data);
    ~WinsockSession() {
        if (error == 0) WSACleanup();
    }
};

struct TcpSocket {
    SOCKET handle = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    ~TcpSocket() {
        if (handle != INVALID_SOCKET) closesocket(handle);
    }
};

TcpStatus classify(int error) {
    switch (error) {
        case 0: return TcpStatus::Connected;
        case WSAECONNREFUSED: return TcpStatus::Refused;
        case WSAETIMEDOUT: return TcpStatus::Timeout;
        default: return TcpStatus::NetworkError;
    }
}
}  // namespace

TcpResult checkTcp(const std::string& ipv4, int port, int timeoutMs) {
    if (port < 1 || port > 65535 || timeoutMs <= 0 ||
        ipv4.find('\0') != std::string::npos) {
        return {TcpStatus::InvalidArgument, 0, 0};
    }

    WinsockSession session;
    if (session.error) return {TcpStatus::NetworkError, 0, session.error};

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(static_cast<unsigned short>(port));
    int parsed = inet_pton(AF_INET, ipv4.c_str(), &address.sin_addr);
    if (parsed == 0) return {TcpStatus::InvalidArgument, 0, 0};
    if (parsed < 0) return {TcpStatus::NetworkError, 0, WSAGetLastError()};

    TcpSocket client;
    SOCKET fd = client.handle;
    if (fd == INVALID_SOCKET) return {TcpStatus::NetworkError, 0, WSAGetLastError()};
    u_long nonblocking = 1;
    if (ioctlsocket(fd, FIONBIO, &nonblocking) == SOCKET_ERROR) {
        return {TcpStatus::NetworkError, 0, WSAGetLastError()};
    }

    using Clock = std::chrono::steady_clock;
    const auto start = Clock::now();
    const auto deadline = start + std::chrono::milliseconds(timeoutMs);
    auto finish = [start](TcpStatus status, int error) {
        std::chrono::duration<double, std::milli> elapsed = Clock::now() - start;
        return TcpResult{status, elapsed.count(), error};
    };

    if (connect(fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == 0) {
        return finish(TcpStatus::Connected, 0);
    }
    int error = WSAGetLastError();
    if (error != WSAEWOULDBLOCK) return finish(classify(error), error);

    // Winsock signals success in writefds and failure in exceptfds.
    fd_set writable, failed;
    FD_ZERO(&writable);
    FD_ZERO(&failed);
    FD_SET(fd, &writable);
    FD_SET(fd, &failed);
    const auto remaining = std::chrono::ceil<std::chrono::microseconds>(
        deadline - Clock::now()).count();
    if (remaining <= 0) return finish(TcpStatus::Timeout, 0);
    timeval wait{static_cast<long>(remaining / 1000000),
                 static_cast<long>(remaining % 1000000)};
    int ready = select(0, nullptr, &writable, &failed, &wait);
    if (ready == SOCKET_ERROR) return finish(TcpStatus::NetworkError, WSAGetLastError());
    if (ready == 0) return finish(TcpStatus::Timeout, 0);

    int size = sizeof(error);
    if (getsockopt(fd, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&error), &size)
        == SOCKET_ERROR) {
        return finish(TcpStatus::NetworkError, WSAGetLastError());
    }
    return finish(classify(error), error);
}
