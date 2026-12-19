#include "dns.h"

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <sys/socket.h>
#include <netdb.h>
#endif

#include <memory>

namespace dns {
namespace {

#ifdef _WIN32
class Winsock {
public:
    Winsock() {
        WSADATA data{};
        error = WSAStartup(MAKEWORD(2, 2), &data);
    }

    ~Winsock() {
        if (error == 0) {
            WSACleanup();
        }
    }

    Winsock(const Winsock&) = delete;
    Winsock& operator=(const Winsock&) = delete;

    int error;
};
#endif

std::string resolverError(int code) {
#ifdef _WIN32
    // Some Winsock installations return an empty string from gai_strerrorA.
    const char* message = "Winsock resolver error";
    switch (code) {
    case EAI_NONAME: message = "Host not found"; break;
    case WSANO_DATA: message = "No address records found"; break;
    case EAI_AGAIN: message = "Temporary name resolution failure"; break;
    case EAI_FAIL: message = "Name resolution failed"; break;
    case EAI_MEMORY: message = "Insufficient memory"; break;
    case WSAETIMEDOUT: message = "Name resolution timed out"; break;
    }
#else
    const char* message = gai_strerror(code);
#endif
    return std::string(message ? message : "Resolver error") + " (" + std::to_string(code) + ")";
}

} // namespace

Result resolve(const std::string& host) {
    Result result;
    if (host.empty() || host.find('\0') != std::string::npos) {
        result.error = "Invalid hostname";
        return result;
    }

#ifdef _WIN32
    Winsock winsock;
    if (winsock.error != 0) {
        result.error = "Winsock initialization failed (" + std::to_string(winsock.error) + ")";
        return result;
    }
#endif

    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* raw = nullptr;
    const auto start = std::chrono::steady_clock::now();
    const int status = getaddrinfo(host.c_str(), nullptr, &hints, &raw);
    result.elapsed = std::chrono::steady_clock::now() - start;
    if (status != 0) {
        result.error = resolverError(status);
        return result;
    }

    std::unique_ptr<addrinfo, decltype(&freeaddrinfo)> list(raw, &freeaddrinfo);
    if (!list || !list->ai_addr) {
        result.error = "No IPv4 address returned";
        return result;
    }

    char address[NI_MAXHOST]{};
    const int error = getnameinfo(list->ai_addr, static_cast<socklen_t>(list->ai_addrlen),
                                  address, sizeof(address), nullptr, 0, NI_NUMERICHOST);
    if (error != 0) {
        result.error = "Cannot format address: " + resolverError(error);
        return result;
    }
    result.ipv4 = address;
    return result;
}

} // namespace dns
