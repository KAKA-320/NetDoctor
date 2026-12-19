#pragma once

#include <chrono>
#include <optional>
#include <string>

namespace dns {

struct Result {
    std::string ipv4;
    std::optional<std::chrono::duration<double, std::milli>> elapsed;
    std::string error;
};

// Returns the first IPv4 address. The resolver may use its cache or the hosts file.
Result resolve(const std::string& host);

} // namespace dns
