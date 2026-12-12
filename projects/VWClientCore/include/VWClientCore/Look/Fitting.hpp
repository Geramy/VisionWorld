#pragma once

#include <VWShared/Avatar/AvatarLook.hpp>

#include <memory>
#include <mutex>
#include <utility>

namespace vw::client {

/// One wearer's body between the drawing thread, which wants it, and the thread that makes
/// it. While a slider is dragged the wearer keeps the last body that is finished, and what
/// was wanted in between is never made.
template <typename Body>
class Fitting {
public:
    using Look = std::shared_ptr<const avatar::AvatarLook>;
    using Made = std::shared_ptr<const Body>;

    /// Says what is wanted now. True when somebody has to call `work` for it.
    [[nodiscard]] bool want(const Look& look) {
        const std::scoped_lock lock{mutex_};
        if (look == wanted_ || (wanted_ != nullptr && *look == *wanted_)) {
            return false;
        }
        wanted_ = look;
        return !std::exchange(is_working_, true);
    }

    /// Makes bodies until the last one is what is wanted. `make` gets a look and returns a
    /// `Made`, which is null for someone who needs no body of their own.
    void work(const auto& make) {
        while (const auto look = next()) {
            auto made = make(*look);
            const std::scoped_lock lock{mutex_};
            made_ = std::move(made);
            made_for_ = look;
        }
    }

    /// Null while there is none.
    [[nodiscard]] Made made() const {
        const std::scoped_lock lock{mutex_};
        return made_;
    }

private:
    [[nodiscard]] Look next() {
        const std::scoped_lock lock{mutex_};
        is_working_ = wanted_ != made_for_;
        return is_working_ ? wanted_ : nullptr;
    }

    mutable std::mutex mutex_;
    Look wanted_;
    Look made_for_;
    Made made_;
    bool is_working_ = false;
};

}  // namespace vw::client
