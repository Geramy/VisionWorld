#pragma once

#include <VWClientCore/Scene/SceneList.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <vector>

namespace vw::client {

/// Someone in the middle of a scene who looks to -z, with one eye 3 cm to each side.
class SceneFixture : public testing::Test {
protected:
    using Instances = std::vector<SceneInstance>;

    static constexpr float kPixels = 1950.0F;
    /// An eye sees this far to each side for each metre ahead.
    static constexpr float kWidth = 1.0F;
    static constexpr float kEye = 0.03F;

    /// An eye that far to the right. Depth grows towards the eye, as in the app.
    [[nodiscard]] static SceneView::Matrix eye(float right) {
        return {1.0F / kWidth, 0, 0, 0, 0, 1.0F / kWidth, 0, 0, 0, 0, 0, -1, -right / kWidth, 0, 0.1F, 0};
    }
    [[nodiscard]] static SceneView view(const wire::WorldPosition& origin = {}) {
        static const std::vector kEyes{eye(-kEye), eye(kEye)};
        return {origin, {}, kEyes, kPixels};
    }

    [[nodiscard]] static SceneThing at(float x, float y, float z, std::uint32_t record = 0) {
        return {.model = 0, .place = {x, y, z}, .turn = {}, .size = {1, 1, 1}, .record = record, .color = 0};
    }

    [[nodiscard]] Instances look(const SceneView& from = view()) {
        list_.look(from);
        Instances out(list_.count());
        list_.write(out);
        return out;
    }

    /// Round, 1 m wide, with 960, 240 and 60 triangles.
    static constexpr SceneModel kBall{.state = 1,
                                      .low = {-0.5F, -0.5F, -0.5F},
                                      .high = {0.5F, 0.5F, 0.5F},
                                      .levels = 3,
                                      .triangle_areas = {3.14F / 960, 3.14F / 240, 3.14F / 60}};

    SceneList list_;
};

}  // namespace vw::client
