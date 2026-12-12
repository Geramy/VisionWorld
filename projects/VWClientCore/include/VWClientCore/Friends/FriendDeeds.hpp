#pragma once

#include <VWClientCore/Friends/FriendsLink.hpp>

#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>

namespace vw::client {

/// What the player does to people where they meet them in the world, and how it went. One
/// thread may use it to do things while another asks for the words.
class FriendDeeds {
public:
    explicit FriendDeeds(std::shared_ptr<FriendsLink> friends) : friends_(std::move(friends)) {}

    [[nodiscard]] std::shared_ptr<const FriendsView> view() const { return friends_->view(); }

    void wish(const land::FriendRequest& deed);
    /// What became of the last wish, in English. Empty while there is nothing new to say. The
    /// one who asked also hears when the other agrees.
    [[nodiscard]] std::string take_notice();

private:
    std::shared_ptr<FriendsLink> friends_;
    std::mutex mutex_;
    std::optional<land::FriendRequest> awaited_;
    std::string said_;
};

}  // namespace vw::client
