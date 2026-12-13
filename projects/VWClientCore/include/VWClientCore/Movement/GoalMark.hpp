#pragma once

#include <VWClientCore/Movement/WalkGoal.hpp>
#include <VWClientCore/Ownership/LandBorders.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <numbers>
#include <optional>
#include <vector>

namespace vw::client {

/// A ring of light on the ground where a walk leads to, so that the player sees that their
/// hold was understood.
class GoalMark {
public:
    static constexpr float kMetres = 0.6F;
    static constexpr int kSteps = 24;

    /// Null without a goal.
    template <typename Ground>
    [[nodiscard]] LandBorders::Steps at(const std::optional<WalkGoal::Place>& goal,
                                        const Ground& ground) {
        // It follows a person in small steps, as each new ring takes some work.
        constexpr float kMovedMetres = 0.25F;
        if (!goal) {
            ring_.reset();
        } else if (!ring_ || std::hypot(goal->x - place_.x, goal->z - place_.z) > kMovedMetres) {
            place_ = *goal;
            ring_ = around(ground);
        }
        return ring_;
    }

    /// The ring is laid anew, on the same ground.
    void carry() { ring_.reset(); }

private:
    template <typename Ground>
    [[nodiscard]] LandBorders::Steps around(const Ground& ground) const {
        const auto point = [&](int step) {
            const auto angle = 2.0F * std::numbers::pi_v<float> * static_cast<float>(step) / kSteps;
            const auto x = place_.x + kMetres * std::sin(angle);
            const auto z = place_.z + kMetres * std::cos(angle);
            return wire::Vec3{x, std::max(ground.at(x, z).height, ground.water_at(x, z)), z};
        };
        auto steps = std::make_shared<std::vector<OutlineWalk::Step>>();
        for (int step = 0; step < kSteps; ++step) {
            steps->push_back({point(step), point(step + 1)});
        }
        return steps;
    }

    WalkGoal::Place place_;
    LandBorders::Steps ring_;
};

}  // namespace vw::client
