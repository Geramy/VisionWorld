#pragma once

#include <VWShared/Net/Socket.hpp>

#include <chrono>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace vw::nexus {

/// Says and hears whole messages on a connection that never makes one wait.
class LocalTalk {
public:
    using TimePoint = std::chrono::steady_clock::time_point;

    /// False when the other side is gone or does not listen until `deadline`.
    [[nodiscard]] static bool say(const net::Socket& connection, std::string_view message,
                                  TimePoint deadline);

    /// Reads until there are `most` bytes or the other side has closed. Nothing
    /// when neither happens until `deadline`.
    [[nodiscard]] static std::optional<std::string> hear(const net::Socket& connection,
                                                         std::size_t most, TimePoint deadline);
};

}  // namespace vw::nexus
