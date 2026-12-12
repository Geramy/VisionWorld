#pragma once

#include <VWClientCore/Friends/FriendDeeds.hpp>
#include <VWClientCore/Options/OptionList.hpp>

#include <memory>

namespace vw::client {

/// What the player can do with someone they look at: ask to be friends, and block them.
class PeopleOptions {
public:
    static void add(OptionList& options, const std::shared_ptr<FriendDeeds>& deeds);
};

}  // namespace vw::client
