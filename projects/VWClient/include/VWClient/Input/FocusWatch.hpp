#pragma once

#import <Foundation/Foundation.h>

#include <atomic>
#include <memory>

namespace vw::client {

/// Knows when the player is busy with another app or with the system, and so may not see
/// the world.
class FocusWatch {
public:
    FocusWatch();
    ~FocusWatch();
    FocusWatch(const FocusWatch&) = delete;
    FocusWatch& operator=(const FocusWatch&) = delete;

    /// On any thread.
    [[nodiscard]] bool has_focus() const { return *has_focus_; }

private:
    [[nodiscard]] id watch(NSNotificationName name, bool has_focus);

    /// Shared with the observers, as one of them may still run when this ends.
    std::shared_ptr<std::atomic<bool>> has_focus_ = std::make_shared<std::atomic<bool>>(true);
    id on_gone_;
    id on_back_;
};

}  // namespace vw::client
