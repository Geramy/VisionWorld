#include <VWClientCore/Body/BoneFrames.hpp>

#include <VWClientCore/Body/SkirtBones.hpp>

#include <optional>
#include <utility>

namespace vw::client {

using namespace body;
using avatar::Bone;
using avatar::BodyPart;
using avatar::Skeleton;

namespace {

BoneFrames::Frame frame_of(const Rotation& r, const Vector3& place, float scale, const Vector3& rest) {
    const auto twice = 2.0F * scale;
    const Vector3 x{scale - twice * (r.y * r.y + r.z * r.z), twice * (r.x * r.y + r.w * r.z),
                    twice * (r.x * r.z - r.w * r.y)};
    const Vector3 y{twice * (r.x * r.y - r.w * r.z), scale - twice * (r.x * r.x + r.z * r.z),
                    twice * (r.y * r.z + r.w * r.x)};
    const Vector3 z{twice * (r.x * r.z + r.w * r.y), twice * (r.y * r.z - r.w * r.x),
                    scale - twice * (r.x * r.x + r.y * r.y)};
    const auto moved = place - x * rest.x - y * rest.y - z * rest.z;
    return {{x.x, y.x, z.x, moved.x, x.y, y.y, z.y, moved.y, x.z, y.z, z.z, moved.z}};
}

/// The turns and moves that face shapes ask of the jaw and the eyes.
struct Driven {
    struct Change {
        Rotation turn;
        Vector3 move;
    };
    std::array<Change, 3> bones{};
    static constexpr std::size_t kFirst = static_cast<std::size_t>(Bone::LeftEye);

    explicit Driven(const avatar::BodyPose& pose) {
        static_assert(static_cast<std::size_t>(Bone::RightEye) == kFirst + 1 &&
                      static_cast<std::size_t>(Bone::Jaw) == kFirst + 2);
        for (const auto& drive : Skeleton::kDrives) {
            const auto amount = pose.face(drive.shape);
            if (amount > 0.0F) {
                auto& bone = bones[static_cast<std::size_t>(drive.bone) - kFirst];
                const auto half = degrees(drive.degrees) * amount / 2;
                const auto axis = drive.turn_axis * std::sin(half);
                bone.turn = bone.turn * Rotation{axis.x, axis.y, axis.z, std::cos(half)};
                bone.move = bone.move + drive.move * amount;
            }
        }
    }
};

/// What does not change from pose to pose, in the order of the bones.
struct Link {
    std::size_t parent = 0;
    /// A finger.
    bool is_hand = false;
    /// The arm whose stretch moves this bone away from its parent.
    std::optional<BodyPart> stretched_by;
};

constexpr std::optional<BodyPart> stretched_by(Bone bone) {
    switch (bone) {
        case Bone::LeftLowerArm:
        case Bone::LeftLowerArmTwist:
        case Bone::LeftHand:
            return BodyPart::LeftArm;
        case Bone::RightLowerArm:
        case Bone::RightLowerArmTwist:
        case Bone::RightHand:
            return BodyPart::RightArm;
        default:
            return std::nullopt;
    }
}

constexpr auto kLinks = [] {
    std::array<Link, Skeleton::kBones.size()> links{};
    for (std::size_t index = 0; index < links.size(); ++index) {
        const auto id = Skeleton::kBones.id_at(index);
        const auto& record = Skeleton::kBones[id];
        links[index] = {.parent = record.parent ? static_cast<std::size_t>(*record.parent) : 0,
                        .is_hand = (record.part == BodyPart::LeftHand && id != Bone::LeftHand) ||
                                   (record.part == BodyPart::RightHand && id != Bone::RightHand),
                        .stretched_by = stretched_by(id)};
    }
    return links;
}();

const Rotation& of(std::span<const Rotation> turns, Bone bone) { return turns[static_cast<std::size_t>(bone)]; }

void write_skirt(const BodyShape& shape, float scale, const Vector3& hips, std::span<const Rotation> turns,
                 std::span<BoneFrames::Frame, SkirtBones::kCount> frames) {
    using enum Bone;
    const SkirtBones::Rest rest{.hips = shape.place(Hips),
                                .top = (shape.place(LeftUpperLeg) + shape.place(RightUpperLeg)) * 0.5F,
                                .knees = (shape.place(LeftLowerLeg) + shape.place(RightLowerLeg)) * 0.5F};
    const auto skirt = SkirtBones::of({of(turns, Hips), hips},
                                      {.left_thigh = of(turns, LeftUpperLeg),
                                       .right_thigh = of(turns, RightUpperLeg),
                                       .left_shin = of(turns, LeftLowerLeg),
                                       .right_shin = of(turns, RightLowerLeg)},
                                      {rest.hips * scale, rest.top * scale, rest.knees * scale});
    for (std::size_t i = 0; i < skirt.size(); ++i) {
        frames[i] = frame_of(skirt[i].turn, skirt[i].place, scale, rest.of(static_cast<avatar::HelperBone>(i)));
    }
}

}  // namespace

/// Goes from the hips outwards. A bone begins where the one before it takes that point, so nothing
/// has to be turned from the axes of the body into those of the world. Places are measured from
/// the feet until the end, as small numbers are more exact.
void BoneFrames::write(const avatar::BodyPose& pose, const BodyShape& shape, const BodyPlace& place,
                       bool with_hands, std::span<Frame, kCount> frames) {
    using enum Bone;
    const Driven driven{pose};
    const auto to_world = about_y(place.turn());
    std::array<Rotation, kLinks.size()> turns;
    const auto hips = to_world.turn(pose.hips() * (shape.leg_length() * place.scale));
    turns[0] = to_world * pose.rotation(Hips);
    frames[0] = frame_of(turns[0], hips, place.scale, shape.place(Hips));
    for (std::size_t index = 1; index < kLinks.size(); ++index) {
        const auto& link = kLinks[index];
        const auto& before = frames[link.parent];
        if (link.is_hand && !with_hands) {
            // Stiff fingers move as one with the hand.
            frames[index] = before;
            continue;
        }
        const auto id = static_cast<Bone>(index);
        const auto& rest = shape.place(id);
        auto turn = pose.rotation(id);
        auto joint = rest;
        if (link.stretched_by) {
            joint = joint + shape.between(static_cast<Bone>(link.parent), id) * (pose.stretch(*link.stretched_by) - 1.0F);
        }
        if (const auto own = index - Driven::kFirst; own < driven.bones.size()) {
            turn = turn * driven.bones[own].turn;
            joint = joint + driven.bones[own].move;
        }
        turns[index] = turns[link.parent] * turn;
        frames[index] = frame_of(turns[index], before.place_of(joint), place.scale, rest);
    }
    write_skirt(shape, place.scale, hips, turns, frames.last<SkirtBones::kCount>());
    for (auto& [rows] : frames) {
        rows[3] += place.feet.x;
        rows[7] += place.feet.y;
        rows[11] += place.feet.z;
    }
}

void BoneFrames::hide_head(const BodyShape& shape, std::span<Frame, kCount> frames) {
    const auto& rest = shape.place(Bone::Neck);
    const auto neck = frames[static_cast<std::size_t>(Bone::Neck)].rows;
    const auto row = [&](std::size_t at) {
        return neck[at] * rest.x + neck[at + 1] * rest.y + neck[at + 2] * rest.z + neck[at + 3];
    };
    const Frame point{{0, 0, 0, row(0), 0, 0, 0, row(4), 0, 0, 0, row(8)}};
    std::array<bool, Skeleton::kBones.size()> is_hidden{};
    // Every bone comes after its parent.
    for (std::size_t index = 0; index < is_hidden.size(); ++index) {
        const auto id = Skeleton::kBones.id_at(index);
        is_hidden[index] = id == Bone::Neck || (Skeleton::kBones[id].parent && is_hidden[kLinks[index].parent]);
        if (is_hidden[index]) {
            frames[index] = point;
        }
    }
}

void BoneFrames::broaden(const Vector3& feet, float times, std::span<Frame, kCount> frames) {
    constexpr std::size_t kMove = 3;
    for (auto& [rows] : frames) {
        for (const auto& [first, middle] : {std::pair{std::size_t{0}, feet.x}, std::pair{std::size_t{8}, feet.z}}) {
            for (std::size_t i = first; i < first + 4; ++i) {
                rows[i] *= times;
            }
            rows[first + kMove] += middle * (1.0F - times);
        }
    }
}

Vector3 BoneFrames::place_of(Bone bone, const avatar::BodyPose& pose, const BodyShape& shape) {
    // Who looks this way has the axes of the world.
    constexpr BodyPlace kUnturned{.yaw = -kPi};
    std::array<Frame, kCount> frames;
    write(pose, shape, kUnturned, true, frames);
    return frames[static_cast<std::size_t>(bone)].place_of(shape.place(bone));
}

}  // namespace vw::client
