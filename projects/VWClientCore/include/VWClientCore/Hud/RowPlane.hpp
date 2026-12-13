#pragma once

#include <VWClientCore/View/RoundTarget.hpp>
#include <VWShared/Avatar/Vector3.hpp>

#include <span>
#include <vector>

namespace vw::client {

/// A row of round things as one flat piece, a metre from the eyes and square to them. Each
/// thing is seen there in the same direction as before.
struct RowPlane {
    struct Spot {
        float right = 0.0F;
        float up = 0.0F;
    };

    /// From the eyes to the middle of the piece, and along it, each a metre long.
    avatar::Vector3 ahead;
    avatar::Vector3 right;
    avatar::Vector3 up;
    /// From its middle, in metres.
    std::vector<Spot> spots;

    /// `discs` must not be empty.
    [[nodiscard]] static RowPlane of(const avatar::Vector3& eye, std::span<const RoundTarget> discs);
};

}  // namespace vw::client
