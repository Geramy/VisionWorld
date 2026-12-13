#pragma once

#include <VWClientCore/Friends/FriendDeeds.hpp>
#include <VWClientCore/Options/OptionList.hpp>
#include <VWClientCore/Options/Target.hpp>

#include <functional>
#include <memory>

namespace vw::client {

/// What the player can do about a thing that somebody else put there: report it, and block
/// its owner, whose things and messages they then do without.
class ThingOwnerOptions {
public:
    /// `report` opens the page for that.
    static void add(OptionList& options, const std::shared_ptr<FriendDeeds>& deeds,
                    const std::function<void(const Target&)>& report);
};

}  // namespace vw::client
