#include <VWLand/People/AdmissionRules.hpp>

#include <algorithm>
#include <vector>

namespace vw::land {

bool AdmissionRules::is_held(const DeviceKey& device, PersonId visitor) const {
    const auto* known = people_.devices().find(device);
    if (known == nullptr || known->person == visitor) {
        return false;
    }
    const auto* holder = people_.people().find(known->person);
    return holder != nullptr && holder->is_suspended(now_);
}

bool AdmissionRules::is_worth_noting(const PersonKey& key, const DeviceKey& device) const {
    const auto person = people_.person_with(key);
    if (!person) {
        return true;
    }
    const auto* known = people_.devices().find(device);
    const auto is_fresh = known != nullptr && known->person == *person &&
                          now_ - known->last_seen < Device::kWorthNoting;
    return !is_fresh && !is_held(device, *person);
}

Outcome<PeopleChanges> AdmissionRules::admit(const PersonKey& key, const DeviceKey& device,
                                             PersonId newcomer) const {
    const auto known = people_.person_with(key);
    const auto person = known.value_or(newcomer);
    PeopleChanges changes;
    if (is_held(device, person)) {
        return known ? Outcome<PeopleChanges>{changes} : Refusal::Suspended;
    }
    if (!known) {
        if (people_.people().contains(newcomer)) {
            return Refusal::Taken;
        }
        changes.people.put.push_back({.id = newcomer, .suspended = {}});
        changes.identities.put.push_back({.proof = key, .person = newcomer});
    }
    std::vector<const Device*> others;
    for (const auto& other : people_.devices_of(person)) {
        if (other != device) {
            others.push_back(people_.devices().find(other));
        }
    }
    if (others.size() >= Device::kMaxPerPerson) {
        changes.devices.gone.push_back(
            (*std::ranges::min_element(others, {}, &Device::last_seen))->device);
    }
    changes.devices.put.push_back({.device = device, .person = person, .last_seen = now_});
    return changes;
}

Outcome<PeopleChanges> AdmissionRules::replace_key(PersonId person, const PersonKey& key) const {
    if (!people_.people().contains(person)) {
        return Refusal::NoSuchPerson;
    }
    if (people_.identities().contains(key)) {
        return Refusal::Taken;
    }
    PeopleChanges changes;
    people_.identities().for_each([&](const Identity& identity) {
        if (identity.person == person) {
            changes.identities.gone.push_back(identity.proof);
        }
    });
    changes.identities.put.push_back({.proof = key, .person = person});
    return changes;
}

}  // namespace vw::land
