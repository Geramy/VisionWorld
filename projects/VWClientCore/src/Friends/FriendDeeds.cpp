#include <VWClientCore/Friends/FriendDeeds.hpp>

#include <VWClientCore/Friends/FriendWords.hpp>

#include <string_view>

namespace vw::client {
namespace {

constexpr std::string_view kAsked = "They can see now that you asked.";

/// Empty until the server has said that it is done.
std::string what_became_of(const land::FriendRequest& deed, const KnownFriends& friends) {
    if (const auto* asked = std::get_if<land::AskFriend>(&deed)) {
        const auto state = friends.state_of(asked->person);
        if (state == land::FriendState::Friends) {
            return "You are friends now.";
        }
        return state == land::FriendState::YouAsked ? std::string{kAsked} : "";
    }
    if (const auto* blocked = std::get_if<land::BlockPerson>(&deed)) {
        return friends.has_blocked(blocked->person)
                   ? "You no longer see or hear each other's messages. They are not told."
                   : "";
    }
    return "";
}

}  // namespace

void FriendDeeds::wish(const land::FriendRequest& deed) {
    const std::scoped_lock lock{mutex_};
    awaited_ = deed;
    said_.clear();
    friends_->wish(deed);
}

std::string FriendDeeds::take_notice() {
    const std::scoped_lock lock{mutex_};
    if (!awaited_) {
        return {};
    }
    // Later ones are for other wishes.
    const auto refusal = said_.empty() ? friends_->take_refusal() : std::nullopt;
    auto words = refusal ? FriendWords::about(*refusal)
                         : what_became_of(*awaited_, friends_->view()->friends);
    if (words.empty() || words == said_) {
        return {};
    }
    if (refusal || words != kAsked) {
        awaited_.reset();
    }
    return said_ = words;
}

}  // namespace vw::client
