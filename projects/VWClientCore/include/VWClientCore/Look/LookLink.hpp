#pragma once

#include <VWClientCore/Look/LookReach.hpp>
#include <VWShared/Avatar/AvatarLook.hpp>

#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <utility>

namespace vw::client {

/// Carries the player's own look between the editor and the network thread. Any thread may
/// call anything. It lasts longer than a visit, so what was saved without a connection
/// reaches the server later.
class LookLink {
public:
    using Look = std::shared_ptr<const avatar::AvatarLook>;

    /// A look that the player saved. Each has another number.
    struct Wish {
        Look look;
        std::uint32_t number = 0;
    };

    /// `kept` is what this headset remembers, or null.
    explicit LookLink(Look kept = nullptr) : own_(std::move(kept)) {}

    /// Null for someone who has never chosen, here or elsewhere.
    [[nodiscard]] Look own() const {
        const std::scoped_lock lock{mutex_};
        return own_;
    }
    [[nodiscard]] LookReach reach() const {
        const std::scoped_lock lock{mutex_};
        return reach_;
    }

    void save(Look look) {
        const std::scoped_lock lock{mutex_};
        own_ = std::move(look);
        wish_ = Wish{own_, ++wishes_};
        reach_ = reach_ == LookReach::Guest ? LookReach::Guest : LookReach::OnlyHere;
    }
    /// What the server has yet to agree to.
    [[nodiscard]] std::optional<Wish> wish() const {
        const std::scoped_lock lock{mutex_};
        return wish_;
    }
    /// The server answered the wish with this number.
    void settle(std::uint32_t number, LookReach reach) {
        const std::scoped_lock lock{mutex_};
        if (wish_ && wish_->number == number) {
            wish_.reset();
            reach_ = reach;
        }
    }

    /// The server says how the player looks. Their newer wish counts more.
    void hear(Look look) {
        const std::scoped_lock lock{mutex_};
        if (!wish_ && look != nullptr) {
            own_ = std::move(look);
            reach_ = LookReach::Everyone;
        }
    }
    void set_reach(LookReach reach) {
        const std::scoped_lock lock{mutex_};
        reach_ = reach;
    }

private:
    mutable std::mutex mutex_;
    Look own_;
    std::optional<Wish> wish_;
    std::uint32_t wishes_ = 0;
    LookReach reach_ = LookReach::OnlyHere;
};

}  // namespace vw::client
