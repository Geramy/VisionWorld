#pragma once

#include <string>
#include <string_view>

namespace vw::client {

/// The name others see above a player's head.
class DisplayName {
public:
    static constexpr std::string_view kNobody = "Visitor";

    /// Makes what someone typed fit to send, as a server lets nobody in whose name
    /// is empty or too long. Never cuts a character in half. `typed` is UTF-8.
    [[nodiscard]] static std::string from(std::string_view typed);
};

}  // namespace vw::client
