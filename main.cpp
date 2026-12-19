#include "cli.h"

#include <iostream>
#include <string_view>

int main(int argc, char* argv[]) {
    if (argc == 2 && (std::string_view(argv[1]) == "--help" || std::string_view(argv[1]) == "-h")) {
        printHelp(std::cout);
        return 0;
    }
    const auto request = parseRequest(argc, argv);
    if (!request) {
        printHelp(std::cerr);
        return 1;
    }

    const auto result = runDiagnostics(*request);
    int status = 0;
    if (!result.dnsResult.error.empty()) status = 2;
    else if (result.tcpResult && result.tcpResult->status != TcpStatus::Connected) status = 3;
    printDiagnostics(status == 0 ? std::cout : std::cerr, result);
    return status;
}
