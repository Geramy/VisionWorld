#pragma once

#include <VWClientCore/Friends/FriendDeeds.hpp>
#include <VWClientCore/Options/OptionList.hpp>

#include <functional>
#include <memory>

namespace vw::client {

/// What the player can do with someone they look at: ask to be friends, write to them,
/// and block them.
class PeopleOptions {
public:
    static void add(OptionList& options, const std::shared_ptr<FriendDeeds>& deeds,
                    const std::function<void(PersonId)>& write);
};

}  // namespace vw::client
