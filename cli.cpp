#include "cli.h"

#include <ostream>

void printHelp(std::ostream& out) {
    out << "Usage: NetDoctor <hostname>\n"
        << "       NetDoctor --help\n"
        << "       NetDoctor -h\n"
        << "Example: NetDoctor example.com\n";
}
