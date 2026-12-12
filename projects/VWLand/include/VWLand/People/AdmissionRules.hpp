#pragma once

#include <VWLand/Core/Outcome.hpp>
#include <VWLand/People/People.hpp>

namespace vw::land {

/// Who someone is when they arrive. Whoever asks must have seen proof of both keys.
class AdmissionRules {
public:
    AdmissionRules(const People& people, Time now) : people_(people), now_(now) {}

    /// False when all about this visit is written down already.
    [[nodiscard]] bool is_worth_noting(const PersonKey& key, const DeviceKey& device) const;

    /// Finds the person with the key, or makes `newcomer` that person, and writes down
    /// the device as theirs. The device of someone who is suspended stays theirs and
    /// brings no new people, or they could come back as a stranger.
    [[nodiscard]] Outcome<PeopleChanges> admit(const PersonKey& key, const DeviceKey& device,
                                               PersonId newcomer) const;

    /// From now on only the new key is this person.
    [[nodiscard]] Outcome<PeopleChanges> replace_key(PersonId person, const PersonKey& key) const;

private:
    /// Whether it belongs to someone else who is suspended.
    [[nodiscard]] bool is_held(const DeviceKey& device, PersonId visitor) const;

    const People& people_;
    Time now_;
};

}  // namespace vw::land
