#pragma once

#include <VWLand/Office/LandBooks.hpp>
#include <VWServer/World/PlayerSession.hpp>
#include <VWShared/Friends/FriendPresence.hpp>
#include <VWShared/Friends/OwnFriends.hpp>

namespace vw::server {

/// What someone may know about the people they have to do with.
class FriendBook {
public:
    explicit FriendBook(const land::LandBooks& books) : books_(books) {}

    /// Requests of those they blocked are left out.
    [[nodiscard]] land::OwnFriends list_of(PersonId person) const;

    /// What `who` may know about a friend. `session` is null when the friend is away.
    [[nodiscard]] land::FriendPresence presence_for(PersonId who, PersonId other,
                                                    const PlayerSession* session) const;

    /// Whether `who` may come to `host` from anywhere.
    [[nodiscard]] bool may_visit(PersonId who, PersonId host) const {
        return books_.people.openness_of(host, who) >= land::Openness::Visits;
    }

    /// Whether `who` may know that `other` exists without seeing them: they have asked each
    /// other, or are in a group together.
    [[nodiscard]] bool are_acquainted(PersonId who, PersonId other) const;

private:
    const land::LandBooks& books_;
};

}  // namespace vw::server
