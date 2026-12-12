#include <VWLand/People/AdmissionRules.hpp>

#include <VWLand/Core/Name.hpp>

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

bool AdmissionRules::is_worth_noting(const Arrival& arrival) const {
    const auto person = people_.person_with(arrival.key);
    if (!person) {
        return true;
    }
    if (is_name(arrival.name) && people_.people().find(*person)->name != arrival.name) {
        return true;
    }
    const auto* known = people_.devices().find(arrival.device);
    const auto is_fresh = known != nullptr && known->person == *person &&
                          now_ - known->last_seen < Device::kWorthNoting;
    return !is_fresh && !is_held(arrival.device, *person);
}

Outcome<PeopleChanges> AdmissionRules::admit(const Arrival& arrival, PersonId newcomer) const {
    const auto known = people_.person_with(arrival.key);
    if (!known && people_.people().contains(newcomer)) {
        return Refusal::Taken;
    }
    const auto is_on_held_device = is_held(arrival.device, known.value_or(newcomer));
    if (!known && is_on_held_device) {
        return Refusal::Suspended;
    }
    PeopleChanges changes;
    auto person = known ? *people_.people().find(*known)
                        : Person{.id = newcomer, .name = {}, .suspended = {}};
    const auto has_new_name = is_name(arrival.name) && arrival.name != person.name;
    if (has_new_name) {
        person.name = arrival.name;
    }
    if (!known || has_new_name) {
        changes.people.put.push_back(person);
    }
    if (!known) {
        changes.identities.put.push_back({.proof = arrival.key, .person = newcomer});
    }
    if (!is_on_held_device) {
        note_device(arrival.device, person.id, changes.devices);
    }
    return changes;
}

void AdmissionRules::note_device(const DeviceKey& device, PersonId person,
                                 Changes<Device>& changes) const {
    std::vector<const Device*> others;
    for (const auto& other : people_.devices_of(person)) {
        if (other != device) {
            others.push_back(people_.devices().find(other));
        }
    }
    if (others.size() >= Device::kMaxPerPerson) {
        changes.gone.push_back(
            (*std::ranges::min_element(others, {}, &Device::last_seen))->device);
    }
    changes.put.push_back({.device = device, .person = person, .last_seen = now_});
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
