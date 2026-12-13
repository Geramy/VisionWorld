#pragma once

#include <VWClientCore/Look/LookReach.hpp>
#include <VWShared/Avatar/AvatarLook.hpp>

#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <utility>

namespace vw::client {

/// What the device remembers between two starts of the app.
struct KeptLook {
    /// Null for someone who has never chosen.
    std::shared_ptr<const avatar::AvatarLook> look;
    /// Whether the server has yet to hear of it.
    bool waits = false;
};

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

    /// `keep` is called from any thread with what to remember, and must not call this.
    explicit LookLink(KeptLook kept = {}, std::function<void(const KeptLook&)> keep = {})
        : own_(std::move(kept.look)), keep_(std::move(keep)) {
        if (own_ != nullptr && kept.waits) {
            wish_ = Wish{own_, ++wishes_};
        }
    }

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
        keep();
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
            if (reach == LookReach::WithoutSkin) {
                auto left = *own_;
                left.set_painted_skin({});
                own_ = std::make_shared<const avatar::AvatarLook>(std::move(left));
            }
            keep();
        }
    }

    /// The server says how the player looks. Their newer wish counts more.
    void hear(const Look& look) {
        const std::scoped_lock lock{mutex_};
        if (!wish_ && look != nullptr) {
            const bool is_known = own_ != nullptr && *own_ == *look;
            own_ = look;
            reach_ = is_known && reach_ == LookReach::WithoutSkin ? reach_ : LookReach::Everyone;
            keep();
        }
    }
    void set_reach(LookReach reach) {
        const std::scoped_lock lock{mutex_};
        reach_ = reach;
    }

private:
    void keep() const {
        if (keep_) {
            keep_({own_, wish_.has_value()});
        }
    }

    mutable std::mutex mutex_;
    Look own_;
    std::function<void(const KeptLook&)> keep_;
    std::optional<Wish> wish_;
    std::uint32_t wishes_ = 0;
    LookReach reach_ = LookReach::OnlyHere;
};

}  // namespace vw::client
