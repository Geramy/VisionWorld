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
    const auto name = owner();
    if (name.empty()) {
        return is_closed ? "Closed land" : "Someone's land";
    }
    return (is_closed ? "Closed land of " : "Land of ") + name;
}

std::string LandNews::owner() const {
    if (!city || !city->is_claimed()) {
        return {};
    }
    const auto* owner = city->owner_of(city->at(facts.tile));
    return owner != nullptr ? owner->name : std::string{};
}

}  // namespace vw::client
