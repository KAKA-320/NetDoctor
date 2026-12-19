#include "dns.h"

#include <iostream>
#include <string>

int main() {
    const auto loopback = dns::resolve("127.0.0.1");
    if (!loopback.error.empty() || loopback.ipv4 != "127.0.0.1" ||
        !loopback.elapsed || loopback.elapsed->count() < 0) {
        std::cerr << "Expected a usable loopback address and resolution time\n";
        return 1;
    }

    // argv cannot carry an embedded NUL. A C API would silently use the prefix.
    const std::string malformed = std::string("127.0.0.1") + '\0' + "suffix";
    const auto invalid = dns::resolve(malformed);
    if (invalid.error.empty() || !invalid.ipv4.empty() || invalid.elapsed) {
        std::cerr << "Expected rejection before resolving the truncated hostname\n";
        return 1;
    }
    return 0;
}
