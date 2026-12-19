#pragma once

#include "diagnostics.h"

#include <iosfwd>
#include <optional>
#include <string>

struct CliOptions {
    DiagnosticRequest request;
    std::optional<std::string> outputPath;
};

void printHelp(std::ostream& out);
std::optional<CliOptions> parseOptions(int argc, char* argv[]);
