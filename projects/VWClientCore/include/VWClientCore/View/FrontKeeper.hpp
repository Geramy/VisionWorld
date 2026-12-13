#pragma once

#include <VWClientCore/View/HeadPose.hpp>
#include <VWClientCore/View/PagePlace.hpp>

#include <optional>

namespace vw::client {

/// Decides when a page or a map that hangs in the room must come in front of the player again.
/// Everything that covers the middle of the view uses it, so that all of it behaves alike.
///
/// It opens where the head faces, and then stays still: one can look around on it and beside it.
/// Once the head has turned so far that it is out of view, it comes back. It never does while
/// the player uses it, and not before the head has come to rest.
class FrontKeeper {
public:
    /// From the middle of the view to the middle of the thing. A window lies closer when it opens.
    static constexpr float kOutOfViewDegrees = 45.0F;
    static constexpr float kOpensWithinDegrees = 20.0F;
    static constexpr float kPatienceSeconds = 0.5F;
    /// After so many in a row that did not help, the thing stays until the player sees it.
    static constexpr int kTries = 2;

    /// Call it when the player opens it.
    void open() { *this = {}; }

    /// Call it a few times a second or more, with where its middle is in the player's room.
    /// `is_in_use` while a hand is on it or somebody writes. True when it must come now.
    [[nodiscard]] bool update(const wire::Vec3& middle, const HeadPose& head, bool is_in_use,
                              float seconds);

private:
    /// How long the head has faced about the same way.
    class Rest {
    public:
        void update(float yaw, float seconds);
        [[nodiscard]] bool is_long() const { return seconds_ >= kRestSeconds; }

    private:
        static constexpr float kRestSeconds = 0.2F;
        std::optional<float> yaw_;
        float seconds_ = 0.0F;
    };

    [[nodiscard]] bool has_moved(const wire::Vec3& middle);

    Rest rest_;
    std::optional<wire::Vec3> middle_;
    bool has_been_in_front_ = false;
    float seconds_outside_ = 0.0F;
    int tries_ = 0;
};

}  // namespace vw::client
