#pragma once

#include <VWClientCore/Movement/HeldPinches.hpp>

#include <cstdint>
#include <optional>

namespace vw::client {

/// Either hand can walk. The first to pinch does until it lets go, and then the other
/// if it still pinches.
class WalkingHand {
public:
    [[nodiscard]] std::optional<Pinch> choose(const HeldPinches& pinches);

private:
    std::uint32_t walking_ = 0;
};

}  // namespace vw::client
