#pragma once

#include <VWShared/Avatar/TrackedBody.hpp>

#include <optional>

namespace vw::client {

/// Decides when the server has to learn how the player holds themselves: often while they
/// move, and now and then while they keep still.
class PoseSender {
public:
    /// The pose to send now, if any. Both times only compare with each other. `body` is empty
    /// for someone who shows nothing.
    [[nodiscard]] const avatar::TrackedBody* next(const std::optional<avatar::TrackedBody>& body, double now);

private:
    std::optional<avatar::TrackedBody> sent_;
    double sent_at_ = 0.0;
};

}  // namespace vw::client
