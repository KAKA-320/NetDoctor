#include "cli.h"
#include "report.h"

#include <iostream>
#include <string_view>

int main(int argc, char* argv[]) {
    if (argc == 2 && (std::string_view(argv[1]) == "--help" || std::string_view(argv[1]) == "-h")) {
        printHelp(std::cout);
        return 0;
    }
    const auto options = parseOptions(argc, argv);
    if (!options) {
        printHelp(std::cerr);
        return 1;
    }

    const auto result = runDiagnostics(options->request);
    int status = 0;
    if (!result.dnsResult.error.empty()) status = 2;
    else if (result.tcpResult && result.tcpResult->status != TcpStatus::Connected) status = 3;
    const auto report = formatReport(result);
    (status == 0 ? std::cout : std::cerr) << report;
    if (options->outputPath && !saveReport(*options->outputPath, report)) {
        std::cerr << "Cannot save report to '" << *options->outputPath
                  << "'. Choose a new file in a writable directory.\n";
        return 4;
    }
    return status;
}
