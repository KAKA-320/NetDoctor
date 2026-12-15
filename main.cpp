#include "cli.h"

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

    std::cout << "NetDoctor v0.1\n";
    std::cout << "Target: " << host << '\n';

    return 0;
}
