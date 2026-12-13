#pragma once

#include <VWClient/Options/OptionsLink.hpp>
#include <VWClientCore/Chat/ChatLink.hpp>
#include <VWClientCore/Friends/FriendDeeds.hpp>
#include <VWClientCore/World/TravelLink.hpp>
#include <VWShared/Land/LandRequest.hpp>

#include <functional>
#include <memory>
#include <mutex>
#include <string>

namespace vw::client {

/// Does on the main thread what the player chose in the world during one visit: it sends
/// them on their way, asks for land and for friends, and has the words for how that went.
class OptionsHelper : public std::enable_shared_from_this<OptionsHelper> {
public:
    /// What the app shows. Both are called on the main thread.
    struct Views {
        std::function<void(const OptionPage&)> show_options;
        /// Opens the page that asks for the name of a city, see give_name(), or the one
        /// about who may do what on land.
        std::function<void(const std::string& page)> open_page;
    };

    [[nodiscard]] static std::shared_ptr<OptionsHelper> make(std::shared_ptr<TravelLink> travels,
                                                             std::shared_ptr<FriendsLink> friends,
                                                             const std::shared_ptr<ChatLink>& chat,
                                                             std::shared_ptr<RightsLink> rights,
                                                             Views views);

    /// For the drawing thread.
    [[nodiscard]] OptionsLink& link() { return link_; }

    /// These are for the main thread. Claims or renames the city that the player chose last.
    void give_name(std::string name);
    /// What became of something that they asked for, once, in English. Empty when there is
    /// nothing to say.
    [[nodiscard]] std::string take_notice();

private:
    OptionsHelper(std::shared_ptr<TravelLink> travels, std::shared_ptr<FriendsLink> friends,
                  Views views)
        : travels_(std::move(travels)),
          deeds_(std::make_shared<FriendDeeds>(std::move(friends))),
          views_(std::move(views)) {}

    void add_travelling();
    void add_land();

    std::shared_ptr<TravelLink> travels_;
    std::shared_ptr<FriendDeeds> deeds_;
    Views views_;
    OptionsLink link_;
    std::mutex mutex_;
    /// Still without its name.
    land::LandRequest wanted_;
    std::string notice_;
};

}  // namespace vw::client
