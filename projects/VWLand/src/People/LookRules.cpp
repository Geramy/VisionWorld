#include <VWLand/People/LookRules.hpp>

#include <algorithm>
#include <array>

namespace vw::land {
namespace {

using avatar::LookSlot;

/// Underwear is part of every body.
constexpr std::array kWithoutItems{LookSlot::Skin, LookSlot::Eyes, LookSlot::Eyebrows, LookSlot::Makeup,
                                   LookSlot::Underwear};

}  // namespace

Outcome<PeopleChanges> LookRules::wear(PersonId by, const avatar::AvatarLook& look) const {
    const auto* known = people_.people().find(by);
    if (known == nullptr) {
        return Refusal::NoSuchPerson;
    }
    // Other slots may hold items that only newer apps know. Older ones draw what the person
    // came with.
    if (std::ranges::any_of(kWithoutItems, [&](auto slot) { return look.item(slot).id != avatar::LookItemId{}; })) {
        return Refusal::NoSuchItem;
    }
    // The world holds no painted skins yet, and never names to others what it does not hold.
    if (look.painted_skin()) {
        return Refusal::NoSuchItem;
    }
    PeopleChanges changes;
    changes.people.put.push_back(*known);
    changes.people.put.back().look = look;
    return changes;
}

}  // namespace vw::land
