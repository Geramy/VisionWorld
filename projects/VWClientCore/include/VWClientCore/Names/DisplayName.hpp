#pragma once

#include <VWShared/Packets/Session/VWHelloPacket.hpp>

#include <string>
#include <string_view>

namespace vw::client {

/// The name others see above a player's head.
class DisplayName {
public:
    static constexpr std::string_view kNobody = packets::VWHelloPacket::kNobody;

    /// Makes what someone typed fit to send, as a server lets nobody in whose name is
    /// empty, too long or no PlainText. Strong RudeWords make it kNobody here as there.
    [[nodiscard]] static std::string from(std::string_view typed);
};

}  // namespace vw::client
