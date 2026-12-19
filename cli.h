#pragma once

#include "diagnostics.h"

#include <iosfwd>
#include <optional>

void printHelp(std::ostream& out);
std::optional<DiagnosticRequest> parseRequest(int argc, char* argv[]);
void printDiagnostics(std::ostream& out, const DiagnosticResult& result);
