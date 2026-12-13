#pragma once

#include <VWClientCore/Body/BodyPlace.hpp>
#include <VWClientCore/Body/BodyShape.hpp>
#include <VWShared/Avatar/BodyPose.hpp>

#include <array>
#include <cstddef>
#include <span>

namespace vw::client {

/// Where a pose puts the bones of a body in the world, the way the graphics chip wants
/// it: each bone takes a point of the rest pose to its place.
class BoneFrames {
public:
    /// Three rows of a matrix.
    struct Frame {
        std::array<float, 12> rows;

        /// Where a point of the rest pose is now, in the world.
        [[nodiscard]] avatar::Vector3 place_of(const avatar::Vector3& rest) const {
            const auto along = [&](std::size_t row) {
                const auto* r = rows.data() + row * 4;
                return r[0] * rest.x + r[1] * rest.y + r[2] * rest.z + r[3];
            };
            return {along(0), along(1), along(2)};
        }
    };
    static constexpr std::size_t kCount = avatar::Skeleton::kDrawnBones;

    /// `with_hands` is false for people so far away that nobody sees their fingers.
    static void write(const avatar::BodyPose& pose, const BodyShape& shape, const BodyPlace& place,
                      bool with_hands, std::span<Frame, kCount> frames);

    /// Takes away the head and the neck of someone who looks out of that head: all of them
    /// shrink to the point where the neck begins.
    static void hide_head(const BodyShape& shape, std::span<Frame, kCount> frames);

    /// Makes somebody whose feet are at `feet` so many times as broad and deep, but no taller.
    static void broaden(const avatar::Vector3& feet, float times, std::span<Frame, kCount> frames);

    /// Where one bone is, in the axes of the body.
    [[nodiscard]] static avatar::Vector3 place_of(avatar::Bone bone, const avatar::BodyPose& pose,
                                                  const BodyShape& shape);
};

}  // namespace vw::client
