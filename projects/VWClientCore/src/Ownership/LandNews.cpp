#include <VWClientCore/Ownership/LandNews.hpp>

namespace vw::client {

std::string LandNews::title() const {
    switch (facts.state) {
        case land::LandState::Free:
            return facts.claim_refusal == land::Refusal::KeptForAll ? "Land for everyone"
                                                                    : "Free land";
        case land::LandState::Road:
            return "Public road";
        case land::LandState::Owned:
        case land::LandState::Closed:
            break;
    }
    if (facts.actions == land::ActionSet::all()) {
        return "Your land";
    }
    const bool is_closed = facts.state == land::LandState::Closed;
    const auto* known = owner();
    if (known == nullptr || known->name.empty()) {
        return is_closed ? "Closed land" : "Someone's land";
    }
    return (is_closed ? "Closed land of " : "Land of ") + known->name;
}

std::string LandNews::title_for_lemon(bool owner_is_blocked) const {
    if (facts.state == land::LandState::Closed) { return "This land is closed to you."; }
    if (facts.state == land::LandState::Owned && facts.actions != land::ActionSet::all() && owner_is_blocked) {
        return "Someone's land";
    }
    return title();
}

const land::CityPlan::Owner* LandNews::owner() const {
    return city && city->is_claimed() ? city->owner_of(city->at(facts.tile)) : nullptr;
}

}  // namespace vw::client
