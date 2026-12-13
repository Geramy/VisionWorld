#include <VWLand/People/LookRules.hpp>

namespace vw::land {

Outcome<PeopleChanges> LookRules::wear(PersonId by, const avatar::AvatarLook& look) const {
    const auto* known = people_.people().find(by);
    if (known == nullptr) {
        return Refusal::NoSuchPerson;
    }
    // There are no items yet that someone could have.
    const auto& slots = avatar::Skeleton::kSlots;
    for (std::size_t i = 0; i < slots.size(); ++i) {
        if (look.item(slots.id_at(i)).id != avatar::LookItemId{}) {
            return Refusal::NoSuchItem;
        }
    }
    PeopleChanges changes;
    changes.people.put.push_back(*known);
    changes.people.put.back().look = look;
    return changes;
}

}  // namespace vw::land
