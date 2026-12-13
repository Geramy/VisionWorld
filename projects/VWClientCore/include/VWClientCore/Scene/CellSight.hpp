#pragma once

#include <VWClientCore/Scene/SceneStand.hpp>
#include <VWShared/Avatar/Vector3.hpp>

#include <algorithm>
#include <array>

namespace vw::client {

/// What both eyes see, in the frame of a cell.
struct CellSight {
    /// A side of the view of an eye: how far a place is inside, in metres.
    struct Side {
        [[nodiscard]] float inside(float at_x, float at_y, float at_z) const {
            return x * at_x + y * at_y + z * at_z + away;
        }

        float x;
        float y;
        float z;
        float away;
    };
    /// Left, right, below and above. Nothing behind the eye is inside all four.
    using Eye = std::array<Side, 4>;

    /// How deep a place lies in the view of the eye that sees it better. Negative outside.
    [[nodiscard]] float depth(float x, float y, float z) const {
        const auto inside = [&](const Eye& eye) {
            const auto across = std::min(eye[0].inside(x, y, z), eye[1].inside(x, y, z));
            const auto up = std::min(eye[2].inside(x, y, z), eye[3].inside(x, y, z));
            return std::min(across, up);
        };
        return std::max(inside(eyes[0]), inside(eyes[1]));
    }

    std::array<Eye, 2> eyes;
    /// Between the eyes.
    avatar::Vector3 viewer;
    /// That of the cell in the scene.
    SceneStand stand;
    /// How many pixels a metre covers that is one metre away.
    float pixels;
};

}  // namespace vw::client
