#pragma once

#include <VWClientCore/Import/PreviewPose.hpp>
#include <VWClientCore/Ownership/LandBorders.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <vector>

namespace vw::client {

/// A line of light on the ground around a preview, so that nobody takes it for a thing that
/// is really there.
class PreviewMark {
public:
    static constexpr float kAroundMetres = 0.15F;

    template <typename Ground>
    [[nodiscard]] static LandBorders::Steps around(const PreviewPose& pose, const PreviewFacts& facts,
                                                   const Ground& ground,
                                                   const wire::WorldPosition& origin) {
        const auto middle = offset_between(origin, pose.place);
        const auto size = pose.size(facts);
        const auto wide = size.x / 2 + kAroundMetres;
        const auto deep = size.z / 2 + kAroundMetres;
        const auto c = std::cos(pose.yaw);
        const auto s = std::sin(pose.yaw);
        const auto on_ground = [&](float x, float z) {
            const auto east = middle.x() + x * c + z * s;
            const auto south = middle.z() + z * c - x * s;
            return wire::Vec3{east, std::max(ground.at(east, south).height, ground.water_at(east, south)), south};
        };
        const std::array corners{std::array{-wide, -deep}, std::array{wide, -deep}, std::array{wide, deep},
                                 std::array{-wide, deep}};
        auto steps = std::make_shared<std::vector<OutlineWalk::Step>>();
        for (std::size_t side = 0; side < corners.size(); ++side) {
            const auto& from = corners[side];
            const auto& to = corners[(side + 1) % corners.size()];
            const auto metres = std::hypot(to[0] - from[0], to[1] - from[1]);
            const auto count = std::clamp(static_cast<int>(std::ceil(metres)), 1, kMostSteps);
            auto last = on_ground(from[0], from[1]);
            for (int step = 1; step <= count; ++step) {
                const auto share = static_cast<float>(step) / static_cast<float>(count);
                const auto next = on_ground(std::lerp(from[0], to[0], share), std::lerp(from[1], to[1], share));
                steps->push_back({last, next});
                last = next;
            }
        }
        return steps;
    }

private:
    /// On each side.
    static constexpr int kMostSteps = 32;
};

}  // namespace vw::client
