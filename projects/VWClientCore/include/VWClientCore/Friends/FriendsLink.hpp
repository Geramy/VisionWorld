#pragma once

#include <VWClientCore/Friends/FriendsView.hpp>
#include <VWClientCore/Friends/Removal.hpp>
#include <VWShared/Friends/FriendRequest.hpp>
#include <VWShared/Land/GroupRequest.hpp>
#include <VWShared/Land/Refusal.hpp>

#include <atomic>
#include <memory>
#include <mutex>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

namespace vw::client {

/// Carries what the player wants of their friends and groups to the network thread, and what the
/// server says back. Any thread may call anything: each call holds the lock only to
/// swap a pointer or a few words.
class FriendsLink {
public:
    using Wish = std::variant<land::FriendRequest, land::GroupRequest>;
    using View = std::shared_ptr<const FriendsView>;

    /// Never null. It stays as it is when something new comes.
    [[nodiscard]] View view() const {
        const std::scoped_lock lock{mutex_};
        return view_;
    }
    void show(View view) {
        const std::scoped_lock lock{mutex_};
        view_ = std::move(view);
    }

    void wish(Wish deed) {
        const std::scoped_lock lock{mutex_};
        if (wishes_.size() < kMostWishes) {
            wishes_.push_back(std::move(deed));
        }
    }
    [[nodiscard]] std::vector<Wish> take_wishes() {
        const std::scoped_lock lock{mutex_};
        return std::exchange(wishes_, {});
    }

    void refuse(land::Refusal why) {
        const std::scoped_lock lock{mutex_};
        refusal_ = why;
    }
    /// Why the server did not do what the player last wanted, once.
    [[nodiscard]] std::optional<land::Refusal> take_refusal() {
        const std::scoped_lock lock{mutex_};
        return std::exchange(refusal_, std::nullopt);
    }

    void note(Removal removal) { removal_ = removal; }
    [[nodiscard]] Removal removal() const { return removal_; }

private:
    /// Nobody taps more often than this while there is no connection.
    static constexpr std::size_t kMostWishes = 20;

    std::atomic<Removal> removal_ = Removal::None;
    mutable std::mutex mutex_;
    View view_ = std::make_shared<const FriendsView>();
    std::vector<Wish> wishes_;
    std::optional<land::Refusal> refusal_;
};

}  // namespace vw::client
