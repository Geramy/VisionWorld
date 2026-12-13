#pragma once

#include <VWClientCore/Friends/FriendDeeds.hpp>
#include <VWClientCore/Options/OptionList.hpp>

#include <functional>
#include <memory>
#include <string>

namespace vw::client {

/// What the player can do with someone they look at: ask to be friends, write to them,
/// block them, and report them.
class PeopleOptions {
public:
    /// What opens a page.
    struct Pages {
        std::function<void(PersonId)> write;
        std::function<void(PersonId, const std::string& name)> report;
    };

    static void add(OptionList& options, const std::shared_ptr<FriendDeeds>& deeds,
                    const Pages& pages);
};

}  // namespace vw::client
