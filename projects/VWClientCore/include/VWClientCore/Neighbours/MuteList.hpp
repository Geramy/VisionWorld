#pragma once

#include <VWShared/Core/Ids.hpp>

#include <mutex>
#include <set>

namespace vw::client {

/// Whom the player does not want to hear until they leave the app. For any thread. The chat
/// remembers for longer, but knows only those who are no guests.
class MuteList {
public:
    void mute(PlayerId player, bool is_on) {
        const std::scoped_lock lock{mutex_};
        if (is_on) {
            players_.insert(player);
        } else {
            players_.erase(player);
        }
    }
    /// Those who come later too.
    void mute_everybody(bool is_on) {
        const std::scoped_lock lock{mutex_};
        is_everybody_muted_ = is_on;
    }

    [[nodiscard]] bool is_everybody_muted() const {
        const std::scoped_lock lock{mutex_};
        return is_everybody_muted_;
    }
    [[nodiscard]] bool is_muted(PlayerId player) const {
        const std::scoped_lock lock{mutex_};
        return is_everybody_muted_ || players_.contains(player);
    }

private:
    mutable std::mutex mutex_;
    std::set<PlayerId> players_;
    bool is_everybody_muted_ = false;
};

}  // namespace vw::client
