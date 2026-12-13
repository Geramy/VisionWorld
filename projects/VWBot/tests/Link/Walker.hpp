#pragma once

#include <VWClientCore/World/PlayerStance.hpp>

#include <cmath>

namespace vw::bot {

/// Someone who runs round and round in their room, whatever the network does.
struct Walker {
    static constexpr float kMetresPerSecond = 4.0F;
    static constexpr float kRadiusMetres = 10.0F;

    [[nodiscard]] static client::PlayerStance at(float seconds) {
        const auto angle = seconds * kMetresPerSecond / kRadiusMetres;
        return {.x = kRadiusMetres * (1.0F - std::cos(angle)), .z = kRadiusMetres * std::sin(angle)};
    }
};

}  // namespace vw::bot
