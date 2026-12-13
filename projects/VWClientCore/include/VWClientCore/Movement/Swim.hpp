#pragma once

#include <VWClientCore/Movement/WalkInput.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

namespace vw::client {

/// Somebody who is out of their depth. They swim where they look: down when they look clearly
/// down, and once they are under water, up as well. Whoever does nothing rises slowly.
class Swim {
public:
    /// Moves on by one frame. `pace` is how fast they would walk there, and `deepest` how far
    /// down they can go, which is nothing where they can stand.
    void advance(const WalkInput& input, float pace, std::optional<float> deepest, float scale,
                 float seconds) {
        is_swimming_ = deepest.has_value();
        if (!deepest) {
            metres_ = sinking_ = 0.0F;
            return;
        }
        const auto speed = std::clamp(input.forward, 0.0F, 1.0F) * pace * kSwimming;
        auto wanted = is_under() ? -kRise * scale : 0.0F;
        if (speed > 0.0F && goes_where_they_look(input)) {
            wanted = -speed * std::sin(input.look_up);
        }
        const auto change = kGently * scale * seconds;
        sinking_ += std::clamp(wanted - sinking_, -change, change);
        const auto next = metres_ + sinking_ * seconds;
        metres_ = std::clamp(next, 0.0F, std::max(*deepest, 0.0F));
        if (metres_ != next) {
            sinking_ = 0.0F;
        }
    }

    [[nodiscard]] bool is_swimming() const { return is_swimming_; }
    /// How far below the place of a swimmer at the surface.
    [[nodiscard]] float metres_under() const { return metres_; }
    /// How fast they go across the map, compared with walking.
    [[nodiscard]] float share_of_pace(const WalkInput& input) const {
        if (!is_swimming_) {
            return 1.0F;
        }
        return goes_where_they_look(input) ? kSwimming * std::cos(input.look_up) : kSwimming;
    }

private:
    static constexpr float kSwimming = 0.6F;
    /// Twenty degrees. Less is how everybody looks at the water before them.
    static constexpr float kDown = -0.35F;
    static constexpr float kRise = 0.3F;
    /// Metres per second, gained in each second.
    static constexpr float kGently = 1.5F;

    [[nodiscard]] bool is_under() const { return metres_ > 0.0F; }
    [[nodiscard]] bool goes_where_they_look(const WalkInput& input) const {
        return is_under() || input.look_up < kDown;
    }

    bool is_swimming_ = false;
    float metres_ = 0.0F;
    float sinking_ = 0.0F;
};

}  // namespace vw::client
