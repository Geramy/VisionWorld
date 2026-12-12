#pragma once

#include <VWLand/Core/Outcome.hpp>
#include <VWLand/People/People.hpp>

#include <optional>
#include <string>

namespace vw::land {

/// How people become friends, what friends may see, and how to be left alone. Nothing
/// that a blocked person can ask for tells them that they are blocked.
class FriendRules {
public:
    explicit FriendRules(const People& people) : people_(people) {}

    /// Asks for a friendship, or agrees to one that the other asked for.
    [[nodiscard]] Outcome<PeopleChanges> befriend(PersonId by, PersonId other) const;

    /// Ends a friendship, or turns down or takes back a request.
    [[nodiscard]] Outcome<PeopleChanges> unfriend(PersonId by, PersonId other) const;

    /// Also ends their friendship, which looks to the other as if `by` had just ended it.
    /// What the other asks for goes on waiting, as if nobody had answered yet.
    /// `known_as` is kept only when it is a good name.
    [[nodiscard]] Outcome<PeopleChanges> block(PersonId by, PersonId other,
                                               const std::string& known_as) const;
    [[nodiscard]] Outcome<PeopleChanges> unblock(PersonId by, PersonId other) const;

    /// What one friend may see of `by`. Empty for what all friends get.
    [[nodiscard]] Outcome<PeopleChanges> open_to(PersonId by, PersonId other,
                                                 const std::optional<Openness>& openness) const;
    [[nodiscard]] Outcome<PeopleChanges> open_to_all(PersonId by, Openness openness) const;

private:
    [[nodiscard]] bool has_room_for_friends(PersonId person) const;
    [[nodiscard]] bool has_room_for_requests(PersonId person) const;

    const People& people_;
};

}  // namespace vw::land
