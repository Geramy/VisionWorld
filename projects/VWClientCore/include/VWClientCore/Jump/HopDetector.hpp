#pragma once

#include <VWClientCore/Jump/HeightTrack.hpp>

#include <optional>

namespace vw::client {

/// Notices when the player really hops. In a hop the head slows down as fast as
/// anything that is thrown up, because the feet have left the floor. Someone who
/// stands up or climbs a step slows down gently.
class HopDetector {
public:
    /// Takes the height of the neck, which nodding and looking up leave alone. True
    /// once for each hop, just after the feet have left the floor.
    bool watch(double seconds, float neck_height);

    /// How far the hop has their own body off the floor now.
    [[nodiscard]] float metres_up() const { return up_; }

private:
    void learn_standing_height(float neck_height, float seconds);
    void follow_hop(float neck_height, float seconds);

    HeightTrack track_;
    double last_seconds_ = 0.0;
    std::optional<float> standing_;
    std::optional<float> took_off_at_;
    float hop_seconds_ = 0.0F;
    float up_ = 0.0F;
};

}  // namespace vw::client
