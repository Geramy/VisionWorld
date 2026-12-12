#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace vw::client {

/// Which server to visit, as a person writes it.
struct ServerAddress {
    static constexpr std::uint16_t kDefaultPort = 7777;

    /// Reads `host`, `host:port` or `[ipv6]:port`. Empty when it is none of these.
    [[nodiscard]] static std::optional<ServerAddress> parse(std::string_view text);

    /// Reads addresses with commas between them. Empty when any of them is wrong.
    [[nodiscard]] static std::vector<ServerAddress> parse_list(std::string_view text);

    std::string host;
    std::uint16_t port = kDefaultPort;
};

}  // namespace vw::client
