#pragma once

#include <VWClientCore/Timing/PlayOut.hpp>
#include <VWShared/Avatar/TrackedBody.hpp>

#include <deque>
#include <optional>

namespace vw::client {

/// Shows how one person holds their head and hands, evenly, however unevenly the news of it
/// comes. It keeps little and waits for nothing, as the times in it come from others.
class PoseStream {
public:
    /// Takes in how they held themselves at the moment `at`. Both times are in seconds of
    /// whoever tells it.
    void hear(double at, const avatar::TrackedBody& body, double now);

    /// Moves on by one frame.
    void advance(float seconds, double now);

    /// Empty when nobody has told anything for a while.
    [[nodiscard]] const std::optional<avatar::TrackedBody>& body() const { return body_; }

    [[nodiscard]] static avatar::TrackedBody mix(const avatar::TrackedBody& a, const avatar::TrackedBody& b,
                                                 float share);

private:
    struct Told {
        double at;
        avatar::TrackedBody body;
    };
    [[nodiscard]] avatar::TrackedBody body_at(double moment) const;

    PlayOut play_out_;
    /// When the newest news is from.
    double newest_ = 0.0;
    /// What to show when. Never more than a few, in order.
    std::deque<Told> told_;
    std::optional<avatar::TrackedBody> body_;
};

}  // namespace vw::client
