#include <VWClientCore/Options/HoldMeaning.hpp>

#include <algorithm>

namespace vw::client {

HoldMeaning meaning_of_hold(PinchUse use, const Target& target, float metres) {
    if (use != PinchUse::Either) {
        return use == PinchUse::Moves ? HoldMeaning::Walk : HoldMeaning::Options;
    }
    if (target.abilities.empty()) {
        return HoldMeaning::Walk;
    }
    const bool is_person = target.companion == CompanionRole::Own ||
        std::ranges::find(target.abilities, Ability::Person) != target.abilities.end();
    return metres <= (is_person ? kNearPersonMetres : kNearGroundMetres) ? HoldMeaning::Options
                                                                         : HoldMeaning::Walk;
}

}  // namespace vw::client
