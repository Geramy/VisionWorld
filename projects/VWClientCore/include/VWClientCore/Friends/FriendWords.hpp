#pragma once

#include <VWShared/Friends/FriendPresence.hpp>
#include <VWShared/Land/Refusal.hpp>

#include <string>

namespace vw::client {

/// What the app says about friends, in English. The app translates it.
class FriendWords {
public:
    /// Why something was not done.
    [[nodiscard]] static std::string about(land::Refusal why);
    /// Where a friend is, as far as they let the player know.
    [[nodiscard]] static std::string about(const land::FriendPresence& presence);
};

}  // namespace vw::client
