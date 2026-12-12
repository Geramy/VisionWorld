#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Friends/Openness.hpp>

#include <optional>
#include <string>
#include <variant>

namespace vw::land {

/// Or agrees, when the other asked first.
struct AskFriend {
    [[nodiscard]] bool operator==(const AskFriend&) const = default;

    PersonId person{};
};

/// Also turns down a request, or takes one back.
struct EndFriendship {
    [[nodiscard]] bool operator==(const EndFriendship&) const = default;

    PersonId person{};
};

struct BlockPerson {
    [[nodiscard]] bool operator==(const BlockPerson&) const = default;

    PersonId person{};
    /// What the one who blocks knows them by. Nobody else ever sees it.
    std::string name;
};

struct UnblockPerson {
    [[nodiscard]] bool operator==(const UnblockPerson&) const = default;

    PersonId person{};
};

struct OpenToFriend {
    [[nodiscard]] bool operator==(const OpenToFriend&) const = default;

    PersonId person{};
    /// Empty for what all friends get.
    std::optional<Openness> openness;
};

struct OpenToFriends {
    [[nodiscard]] bool operator==(const OpenToFriends&) const = default;

    Openness openness = Openness::Nothing;
};

/// What someone wants to do about their friends.
using FriendRequest = std::variant<AskFriend, EndFriendship, BlockPerson, UnblockPerson,
                                   OpenToFriend, OpenToFriends>;

}  // namespace vw::land
