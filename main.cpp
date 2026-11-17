#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Usage: netdoctor <hostname>\n";
        return 1;
    }

    std::string host = argv[1];

    std::cout << "NetDoctor v0.1\n";
    std::cout << "Target: " << host << '\n';

    return 0;
}