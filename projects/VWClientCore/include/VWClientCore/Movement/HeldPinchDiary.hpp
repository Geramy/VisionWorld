#pragma once

#include <VWClientCore/Movement/HeldPinches.hpp>
#include <VWClientCore/View/HeadPose.hpp>

#include <optional>
#include <string>

namespace vw::client {

/// Tells what one hand, the head and the ray of the eyes did while a pinch was held. The
/// system says where the eyes look when a pinch begins; this shows whether it goes on.
class HeldPinchDiary {
public:
    /// Shorter ones are clicks.
    static constexpr float kShortestSeconds = 0.3F;

    /// Call it once a frame. Returns a line about each pinch that was held, when it ends.
    [[nodiscard]] std::optional<std::string> update(const std::optional<Pinch>& pinch,
                                                    const HeadPose& head, float seconds);

private:
    /// Each number is the most that was seen, measured from the beginning.
    struct Entry {
        Pinch pinch;
        HeadPose head;
        float seconds = 0.0F;
        int frames = 0;
        int frames_with_ray = 0;
        float ray_degrees = 0.0F;
        float hand_metres = 0.0F;
        float head_degrees = 0.0F;
    };

    void write(const Pinch& pinch, const HeadPose& head, float seconds);
    [[nodiscard]] std::optional<std::string> finish();

    std::optional<Entry> entry_;
};

}  // namespace vw::client
