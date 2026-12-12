#pragma once

#include <VWLand/People/FriendPair.hpp>
#include <VWShared/Friends/Openness.hpp>

#include <cstddef>
#include <optional>

namespace vw::land {

/// Two friends, or one who asked and one who has not answered.
struct Friendship {
    using Key = FriendPair;

    /// Friends of one person, with those they asked.
    static constexpr std::size_t kMaxPerPerson = 200;
    /// Who asked one person and wait for an answer.
    static constexpr std::size_t kMaxWaiting = 120;

    [[nodiscard]] FriendPair key() const { return people; }
    [[nodiscard]] bool operator==(const Friendship&) const = default;

    /// What one of them lets the other see. Empty for what all their friends get.
    [[nodiscard]] const std::optional<Openness>& openness_of(PersonId person) const {
        return person == people.low ? low_shows : high_shows;
    }
    void open(PersonId person, const std::optional<Openness>& openness) {
        (person == people.low ? low_shows : high_shows) = openness;
    }

    FriendPair people;
    PersonId asked_by{};
    bool is_accepted = false;
    std::optional<Openness> low_shows{};
    std::optional<Openness> high_shows{};
};

}  // namespace vw::land
