#pragma once

#include <VWLand/People/FriendPair.hpp>

namespace vw::land {

/// Two friends, or one who asked and one who has not answered.
struct Friendship {
    using Key = FriendPair;

    [[nodiscard]] FriendPair key() const { return people; }
    [[nodiscard]] bool operator==(const Friendship&) const = default;

    FriendPair people;
    PersonId asked_by{};
    bool is_accepted = false;
};

}  // namespace vw::land
