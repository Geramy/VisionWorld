#pragma once

#include <VWShared/Packets/Movement/VWTravelAnswerPacket.hpp>

#include <string_view>

namespace vw::client {

/// Why the player did not get to where they wanted, in a sentence for them. Empty when they
/// did.
[[nodiscard]] std::string_view why_not(packets::TravelResult result);

}  // namespace vw::client
