#pragma once

#include <VWLand/Core/Outcome.hpp>
#include <VWLand/People/Arrival.hpp>
#include <VWLand/People/People.hpp>

namespace vw::land {

/// Who someone is when they arrive.
class AdmissionRules {
public:
    AdmissionRules(const People& people, Time now) : people_(people), now_(now) {}

    /// False when all about this visit is written down already.
    [[nodiscard]] bool is_worth_noting(const Arrival& arrival) const;

    /// Finds the person with the key, or makes `newcomer` that person, and writes down
    /// the device as theirs. The device of someone who is suspended stays theirs and
    /// brings no new people, or they could come back as a stranger.
    [[nodiscard]] Outcome<PeopleChanges> admit(const Arrival& arrival, PersonId newcomer) const;

    /// From now on only the new key is this person.
    [[nodiscard]] Outcome<PeopleChanges> replace_key(PersonId person, const PersonKey& key) const;

private:
    /// Whether it belongs to someone else who is suspended.
    [[nodiscard]] bool is_held(const DeviceKey& device, PersonId visitor) const;
    void note_device(const DeviceKey& device, PersonId person, Changes<Device>& changes) const;

    const People& people_;
    Time now_;
};

}  // namespace vw::land
