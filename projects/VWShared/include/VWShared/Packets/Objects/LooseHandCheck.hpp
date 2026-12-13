#pragma once

#include <VWSchemas/objects/LooseHand_generated.h>
#include <VWShared/Globe/Place.hpp>

#include <algorithm>
#include <array>
#include <cmath>

namespace vw::packets {

/// What no honest app says about a hand. How far it reaches and what is in it is for others
/// to find out.
struct LooseHandCheck {
    static constexpr float kFastest = 200.0F;

    [[nodiscard]] static bool is_valid(const wire::LooseHand& hand) {
        const std::array speeds{hand.speed_x(), hand.speed_y(), hand.speed_z(),
                                hand.spin_x(),  hand.spin_y(),  hand.spin_z()};
        // What is not a number is not below anything.
        const bool is_slow = std::ranges::all_of(
            speeds, [](float speed) { return std::fabs(speed) < kFastest; });
        const auto size = hand.turn_x() * hand.turn_x() + hand.turn_y() * hand.turn_y() +
                          hand.turn_z() * hand.turn_z() + hand.turn_w() * hand.turn_w();
        return is_slow && size > 0.9F && size < 1.1F && hand.hand() <= 1 && hand.thing() != 0 &&
               globe::Place{hand.x(), hand.y(), hand.z()}.is_valid();
    }
};

}  // namespace vw::packets
