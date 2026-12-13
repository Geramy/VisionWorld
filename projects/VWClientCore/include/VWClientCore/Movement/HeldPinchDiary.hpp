#pragma once

#include <VWClientCore/Hud/ButtonGroup.hpp>
#include <VWClientCore/Movement/HeldPinches.hpp>
#include <VWClientCore/Movement/WalkFacts.hpp>
#include <VWClientCore/View/HeadPose.hpp>

#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace vw::client {

/// Tells about each pinch of one hand where the player looked, who took it, how far it walked
/// or why it did not, and what hand, head and ray did meanwhile. Nobody can see from outside
/// why a pinch did nothing.
class HeldPinchDiary {
public:
    /// What is around in one frame, after everyone had a chance to claim the pinch.
    struct Scene {
        HeadPose head{};
        /// All round buttons, and their names.
        std::span<const ButtonGroup::Place> buttons{};
        std::span<const std::string_view> names{};
        /// Empty while nobody took it.
        std::string_view taker{};
        WalkFacts walk{};
    };

    /// Call it once a frame. Returns a line about each pinch when it ends.
    [[nodiscard]] std::optional<std::string> update(const std::optional<Pinch>& pinch,
                                                    const Scene& scene, float seconds);

private:
    /// Each number is the most that was seen, measured from the beginning.
    struct Entry {
        Pinch pinch;
        HeadPose head{};
        /// Where they looked.
        std::string look;
        std::string_view taker{};
        float seconds = 0.0F;
        int frames = 0;
        int frames_with_ray = 0;
        float ray_degrees = 0.0F;
        float hand_metres = 0.0F;
        float head_degrees = 0.0F;
        float walked_metres = 0.0F;
        /// When it began to move them. Negative before.
        float moving_after = -1.0F;
        bool is_moving = false;
        bool is_still_asked = false;
        int times_put_back = 0;
        bool is_asked = false;
        bool is_travelling = false;
    };

    void write(const Pinch& pinch, const Scene& scene, float seconds);
    [[nodiscard]] static std::string look_of(const Pinch& pinch, const Scene& scene);
    /// What came of it.
    [[nodiscard]] static std::string outcome_of(const Entry& entry);
    [[nodiscard]] std::optional<std::string> finish();

    std::optional<Entry> entry_;
};

}  // namespace vw::client
