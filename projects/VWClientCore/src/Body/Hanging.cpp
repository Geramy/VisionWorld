#include <VWClientCore/Body/Hanging.hpp>

namespace vw::client {

using namespace body;
using avatar::Bone;
using avatar::Skeleton;

namespace {

/// The standard directions of what is up and forward.
constexpr Vector3 kUp{0.0F, 1.0F, 0.0F};
constexpr Vector3 kForward{0.0F, 0.0F, 1.0F};

Vector3 turned(const BoneFrames::Frame& frame, const Vector3& way) {
    return frame.place_of(way) - frame.place_of({});
}

/// The other way round, for a frame that turns and grows alike on all sides.
Vector3 turned_back(const BoneFrames::Frame& frame, const Vector3& way, float square) {
    const auto along = [&](std::size_t column) {
        return (frame.rows[column] * way.x + frame.rows[column + 4] * way.y + frame.rows[column + 8] * way.z) / square;
    };
    return {along(0), along(1), along(2)};
}

}  // namespace

Hanging Hanging::at(avatar::BodyPoint point, const avatar::BodyProportions& proportions) {
    const auto& record = Skeleton::kPoints[point];
    return {.bone = record.parent,
            .place = proportions.position(point) - proportions.position(record.parent),
            .turn = turn_frame(kUp, kForward, record.up, record.forward),
            .size = proportions.length(record.scales_with)};
}

Hanging Hanging::onto(Bone other, std::span<const BoneFrames::Frame, BoneFrames::kCount> bones,
                      const BodyShape& shape) const {
    constexpr float kTiny = 1e-8F;
    const auto& from = bones[static_cast<std::size_t>(bone)];
    const auto& to = bones[static_cast<std::size_t>(other)];
    const auto across = turned(to, {1.0F, 0.0F, 0.0F});
    const auto square = dot(across, across);
    // The head of the player themselves has shrunk to a point.
    if (square < kTiny || dot(turned(from, kUp), turned(from, kUp)) < kTiny) {
        return *this;
    }
    const auto own_point = from.place_of(shape.place(bone) + place);
    const auto into = [&](const Vector3& way) {
        return unit(turned_back(to, turned(from, turn.turn(way)), square));
    };
    auto moved = *this;
    moved.bone = other;
    moved.place = turned_back(to, own_point - to.place_of({}), square) - shape.place(other);
    moved.turn = turn_frame(kUp, kForward, into(kUp), into(kForward));
    return moved;
}

BoneFrames::Frame Hanging::frame(std::span<const BoneFrames::Frame, BoneFrames::kCount> bones,
                                 const BodyShape& shape) const {
    const auto& of_bone = bones[static_cast<std::size_t>(bone)];
    const auto column = [&](const Vector3& axis) { return turned(of_bone, turn.turn(axis) * size); };
    const auto x = column({1.0F, 0.0F, 0.0F});
    const auto y = column(kUp);
    const auto z = column(kForward);
    const auto middle = of_bone.place_of(shape.place(bone) + place);
    return {{x.x, y.x, z.x, middle.x, x.y, y.y, z.y, middle.y, x.z, y.z, z.z, middle.z}};
}

}  // namespace vw::client
