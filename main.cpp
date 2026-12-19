#include "cli.h"
#include "dns.h"

#include <iomanip>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        printHelp(std::cerr);
        return 1;
    }

    const std::string host = argv[1];
    if (host == "--help" || host == "-h") {
        printHelp(std::cout);
        return 0;
    }

    const auto result = dns::resolve(host);
    const bool success = result.error.empty();
    auto& out = success ? std::cout : std::cerr;
    out << "NetDoctor v0.1\n";
    out << "Target: " << host << "\n\n";
    if (success) {
        out << "[PASS] DNS Resolution (IPv4)\n";
        out << "IPv4: " << result.ipv4 << '\n';
    } else {
        out << "[FAIL] DNS Resolution (IPv4): " << result.error << '\n';
    }

    if (result.elapsed) {
        out << "Resolution time: " << std::fixed << std::setprecision(3)
            << result.elapsed->count() << " ms\n";
    }

    return success ? 0 : 2;
}
