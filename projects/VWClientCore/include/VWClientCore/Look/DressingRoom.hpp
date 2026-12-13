#pragma once

#include <VWClientCore/Look/PersonNote.hpp>
#include <VWShared/Avatar/AvatarLook.hpp>

#include <atomic>
#include <memory>
#include <mutex>
#include <utility>

namespace vw::client {

/// What the page where players change their look and the world that shows it tell each
/// other. Any thread may call anything: each call holds the lock only to swap a pointer.
class DressingRoom {
public:
    using Look = std::shared_ptr<const avatar::AvatarLook>;

    /// Puts a figure with this look beside the player, or changes the one that is there.
    void show(Look look) {
        const std::scoped_lock lock{mutex_};
        look_ = std::move(look);
    }
    void hide() { show(nullptr); }
    /// Null while nobody is to be seen.
    [[nodiscard]] Look look() const {
        const std::scoped_lock lock{mutex_};
        return look_;
    }

    /// In radians. The side that the player sees goes to the right.
    void turn(float angle) {
        const std::scoped_lock lock{mutex_};
        turned_ += angle;
    }
    [[nodiscard]] float take_turn() {
        const std::scoped_lock lock{mutex_};
        return std::exchange(turned_, 0.0F);
    }

    /// Null until the people have been read from the app.
    void introduce(PeopleNotes people) {
        const std::scoped_lock lock{mutex_};
        people_ = std::move(people);
    }
    [[nodiscard]] PeopleNotes people() const {
        const std::scoped_lock lock{mutex_};
        return people_;
    }

    /// Whether the hands of the avatar stand for the player's own, so that these need not
    /// be seen.
    void wear_hands(bool are_worn) { wears_hands_ = are_worn; }
    [[nodiscard]] bool wears_hands() const { return wears_hands_; }

private:
    mutable std::mutex mutex_;
    Look look_;
    PeopleNotes people_;
    float turned_ = 0.0F;
    std::atomic<bool> wears_hands_{false};
};

}  // namespace vw::client
