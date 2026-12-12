#include <VWClient/Debug/ScriptedWalk.hpp>

#import <Foundation/Foundation.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>

namespace vw::client {
namespace {

enum class Holding { Nothing, Walking, Turning };

/// The hand moves evenly from one moment to the next.
struct Moment {
    float seconds;
    Holding holding;
    std::uint32_t pinch;
    /// Forwards for the walking hand, to the right for the turning hand.
    float metres;
};

constexpr std::array kScript{
    Moment{0, Holding::Nothing, 0, 0},       Moment{8, Holding::Turning, 1, 0},
    Moment{9.5F, Holding::Turning, 1, 0.26F}, Moment{10, Holding::Nothing, 0, 0},
    Moment{11, Holding::Walking, 2, 0},      Moment{12, Holding::Walking, 2, 0.09F},
    Moment{18, Holding::Walking, 2, 0.09F},  Moment{19, Holding::Walking, 2, 0.16F},
    Moment{48, Holding::Walking, 2, 0.16F},  Moment{49, Holding::Nothing, 0, 0},
    Moment{50, Holding::Turning, 3, 0},      Moment{53, Holding::Turning, 3, -0.50F},
    Moment{54, Holding::Nothing, 0, 0},
};

}  // namespace

ScriptedWalk::ScriptedWalk()
    : is_on_([NSUserDefaults.standardUserDefaults boolForKey:@"ScriptedWalk"]) {}

const HeldPinches& ScriptedWalk::advance(float seconds) {
    now_ += seconds;
    const auto next = std::ranges::upper_bound(kScript, now_, {}, &Moment::seconds);
    const auto& from = *std::prev(next);
    const auto& to = next == kScript.end() ? from : *next;
    const auto length = to.seconds - from.seconds;
    const auto progress = length > 0.0F ? (now_ - from.seconds) / length : 0.0F;
    const auto metres = to.holding == from.holding
                            ? std::lerp(from.metres, to.metres, progress)
                            : from.metres;

    held_.walking = from.holding == Holding::Walking
                        ? std::optional{Pinch{from.pinch, 0.0F, -metres}}
                        : std::nullopt;
    held_.turning = from.holding == Holding::Turning
                        ? std::optional{Pinch{from.pinch, metres, 0.0F}}
                        : std::nullopt;
    return held_;
}

}  // namespace vw::client
