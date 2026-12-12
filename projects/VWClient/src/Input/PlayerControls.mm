#include <VWClient/Input/PlayerControls.hpp>

#include <VWClient/Input/StickReader.hpp>

#import <Foundation/Foundation.h>

#include <cmath>

namespace vw::client {

PlayerControls::PlayerControls(HandReader& hands)
    : hands_(hands),
      pinches_([NSUserDefaults.standardUserDefaults boolForKey:@"TurnWithOtherHand"] ||
               script_.is_on()) {}

WalkInput PlayerControls::read(const PlayerStance& head, float seconds) {
    const auto& pinches = script_.is_on() ? script_.advance(seconds) : hands_.held();
    auto input = pinches_.read(pinches, head);
    const auto sticks = sticks_.read(StickReader::read());
    if (std::hypot(sticks.right, sticks.forward) > std::hypot(input.right, input.forward)) {
        input.right = sticks.right;
        input.forward = sticks.forward;
    }
    input.turns_right += sticks.turns_right;
    return input;
}

}  // namespace vw::client
