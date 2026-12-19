#pragma once

#include <string>

struct DiagnosticResult;

std::string formatReport(const DiagnosticResult& result);
// Create a new file only. A previous report must never be overwritten.
bool saveReport(const std::string& path, const std::string& report);
