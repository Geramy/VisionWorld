#pragma once

#include <VWPhysics/Core/Real3.hpp>
#include <VWShared/Things/Shape.hpp>

#include <cmath>
#include <cstdint>
#include <numbers>
#include <vector>

namespace vw::loom_render {

/// Generates unit-cube (`[-0.5, 0.5]^3`) triangle meshes and analytic smooth-normal flags
/// for all five built-in Vision World primitive shapes (`Box`, `Ball`, `Cylinder`, `Cone`, `Ramp`).
class LoomPrimitives {
public:
    static constexpr std::uint32_t kFlagOverrideColor = 1U << 0U;
    static constexpr std::uint32_t kFlagSmoothBall = 1U << 1U;
    static constexpr std::uint32_t kFlagSmoothCylinder = 1U << 2U;
    static constexpr std::uint32_t kFlagSmoothCone = 1U << 3U;
    static constexpr std::uint32_t kFlagAnalyticBox = 1U << 4U;
    static constexpr std::uint32_t kFlagAlignedBox = 1U << 5U;

    [[nodiscard]] static std::uint32_t smooth_flag_for(things::Shape shape) {
        switch (shape) {
            case things::Shape::Box: return kFlagAnalyticBox;
            case things::Shape::Ball: return kFlagSmoothBall;
            case things::Shape::Cylinder: return kFlagSmoothCylinder;
            case things::Shape::Cone: return kFlagSmoothCone;
            case things::Shape::Ramp:
            default: return 0U;
        }
    }

    static void build(things::Shape shape, std::vector<physics::Real3>& pts,
                      std::vector<std::uint32_t>& idx) {
        pts.clear();
        idx.clear();
        switch (shape) {
            case things::Shape::Ball: build_ball(pts, idx); return;
            case things::Shape::Cylinder: build_cylinder(pts, idx); return;
            case things::Shape::Cone: build_cone(pts, idx); return;
            case things::Shape::Ramp: build_ramp(pts, idx); return;
            case things::Shape::Box:
            default: build_box(pts, idx); return;
        }
    }

private:
    static void build_box(std::vector<physics::Real3>& pts, std::vector<std::uint32_t>& idx) {
        pts = {{-0.5F, -0.5F, -0.5F}, {0.5F, -0.5F, -0.5F}, {0.5F, 0.5F, -0.5F}, {-0.5F, 0.5F, -0.5F},
               {-0.5F, -0.5F,  0.5F}, {0.5F, -0.5F,  0.5F}, {0.5F, 0.5F,  0.5F}, {-0.5F, 0.5F,  0.5F}};
        idx = {0,2,1, 0,3,2,  4,5,6, 4,6,7,  0,1,5, 0,5,4,
               2,3,7, 2,7,6,  0,4,7, 0,7,3,  1,2,6, 1,6,5};
    }

    static void build_ramp(std::vector<physics::Real3>& pts, std::vector<std::uint32_t>& idx) {
        // Cut from lowest edge at -z (y=-0.5) to highest edge at +z (y=+0.5).
        pts = {{-0.5F, -0.5F, -0.5F}, {0.5F, -0.5F, -0.5F},
               {-0.5F, -0.5F,  0.5F}, {0.5F, -0.5F,  0.5F},
               {-0.5F,  0.5F,  0.5F}, {0.5F,  0.5F,  0.5F}};
        idx = {0,1,3, 0,3,2,  // bottom
               2,3,5, 2,5,4,  // back (+z)
               0,4,5, 0,5,1,  // sloped top
               0,2,4,         // left (-x)
               1,5,3};        // right (+x)
    }

    static void build_ball(std::vector<physics::Real3>& pts, std::vector<std::uint32_t>& idx) {
        constexpr int kLat = 10, kLon = 18;
        for (int y = 0; y <= kLat; ++y) {
            const float phi = (static_cast<float>(y) / static_cast<float>(kLat)) * std::numbers::pi_v<float>;
            for (int x = 0; x <= kLon; ++x) {
                const float theta = (static_cast<float>(x) / static_cast<float>(kLon)) * 2.0F * std::numbers::pi_v<float>;
                pts.push_back({0.5F * std::sin(phi) * std::cos(theta), 0.5F * std::cos(phi),
                               0.5F * std::sin(phi) * std::sin(theta)});
            }
        }
        for (int y = 0; y < kLat; ++y) {
            for (int x = 0; x < kLon; ++x) {
                const auto a = static_cast<std::uint32_t>(y * (kLon + 1) + x);
                const auto b = a + static_cast<std::uint32_t>(kLon + 1);
                idx.insert(idx.end(), {a, b, a + 1U, a + 1U, b, b + 1U});
            }
        }
    }

    static void build_cylinder(std::vector<physics::Real3>& pts, std::vector<std::uint32_t>& idx) {
        constexpr std::uint32_t kSeg = 18;
        pts.push_back({0.0F, -0.5F, 0.0F});  // 0: bottom center
        pts.push_back({0.0F,  0.5F, 0.0F});  // 1: top center
        for (std::uint32_t i = 0; i < kSeg; ++i) {
            const float a = (static_cast<float>(i) / static_cast<float>(kSeg)) * 2.0F * std::numbers::pi_v<float>;
            const float cx = 0.5F * std::cos(a), cz = 0.5F * std::sin(a);
            pts.push_back({cx, -0.5F, cz});  // 2 + 2*i
            pts.push_back({cx,  0.5F, cz});  // 3 + 2*i
        }
        for (std::uint32_t i = 0; i < kSeg; ++i) {
            const std::uint32_t n = (i + 1U) % kSeg;
            const std::uint32_t b0 = 2U + 2U * i, t0 = 3U + 2U * i;
            const std::uint32_t b1 = 2U + 2U * n, t1 = 3U + 2U * n;
            idx.insert(idx.end(), {0U, b0, b1,  1U, t1, t0,  b0, t0, t1,  b0, t1, b1});
        }
    }

    static void build_cone(std::vector<physics::Real3>& pts, std::vector<std::uint32_t>& idx) {
        constexpr std::uint32_t kSeg = 18;
        pts.push_back({0.0F, -0.5F, 0.0F});  // 0: base center
        pts.push_back({0.0F,  0.5F, 0.0F});  // 1: apex tip
        for (std::uint32_t i = 0; i < kSeg; ++i) {
            const float a = (static_cast<float>(i) / static_cast<float>(kSeg)) * 2.0F * std::numbers::pi_v<float>;
            pts.push_back({0.5F * std::cos(a), -0.5F, 0.5F * std::sin(a)});  // 2 + i
        }
        for (std::uint32_t i = 0; i < kSeg; ++i) {
            const std::uint32_t b0 = 2U + i;
            const std::uint32_t b1 = 2U + ((i + 1U) % kSeg);
            idx.insert(idx.end(), {0U, b0, b1,  b0, 1U, b1});
        }
    }
};

}  // namespace vw::loom_render
