#pragma once

#include <VWShared/Core/Ids.hpp>

#include <compare>
#include <variant>

namespace vw::chat {

/// Everyone who stands close enough to the one who writes.
struct Nearby {
    [[nodiscard]] auto operator<=>(const Nearby&) const = default;
};

/// Whom a message is for. A person stands for a friend.
using Audience = std::variant<Nearby, PersonId, GroupId>;

}  // namespace vw::chat
