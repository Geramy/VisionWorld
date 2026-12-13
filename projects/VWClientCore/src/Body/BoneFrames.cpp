#include <VWClientCore/Body/BoneFrames.hpp>

#include <VWClientCore/Body/SkirtBones.hpp>

#include <utility>

namespace vw::client {

using namespace body;
using avatar::Bone;
using avatar::BodyPart;
using avatar::Skeleton;

namespace {

using Placed = SkirtBones::Placed;
using AllPlaced = std::array<Placed, Skeleton::kBones.size()>;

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
    std::array<Placed, 3> bones{};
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
                bone.place = bone.place + drive.move * amount;
            }
        }
    }
};

bool is_hand(std::size_t bone) {
    const auto id = Skeleton::kBones.id_at(bone);
    const auto part = Skeleton::kBones[id].part;
    return (part == BodyPart::LeftHand && id != Bone::LeftHand) ||
           (part == BodyPart::RightHand && id != Bone::RightHand);
}

std::size_t parent_of(std::size_t bone) {
    return static_cast<std::size_t>(*Skeleton::kBones[Skeleton::kBones.id_at(bone)].parent);
}

/// How much longer the bone is that ends here.
float stretch_before(const avatar::BodyPose& pose, Bone bone) {
    switch (bone) {
        case Bone::LeftLowerArm:
        case Bone::LeftLowerArmTwist:
        case Bone::LeftHand:
            return pose.stretch(BodyPart::LeftArm);
        case Bone::RightLowerArm:
        case Bone::RightLowerArmTwist:
        case Bone::RightHand:
            return pose.stretch(BodyPart::RightArm);
        default:
            return 1.0F;
    }
}

/// Without the fingers unless `with_hands`.
AllPlaced place_all(const avatar::BodyPose& pose, const BodyShape& shape, bool with_hands) {
    const Driven driven{pose};
    AllPlaced placed;
    for (std::size_t index = 0; index < placed.size(); ++index) {
        if (!with_hands && is_hand(index)) {
            continue;
        }
        const auto id = Skeleton::kBones.id_at(index);
        const auto& record = Skeleton::kBones[id];
        if (!record.parent) {
            placed[index] = {pose.rotation(id), pose.hips() * shape.leg_length()};
            continue;
        }
        const auto& parent = placed[static_cast<std::size_t>(*record.parent)];
        auto step = shape.between(*record.parent, id) * stretch_before(pose, id);
        auto turn = pose.rotation(id);
        if (const auto own = index - Driven::kFirst; own < driven.bones.size()) {
            turn = turn * driven.bones[own].turn;
            step = step + driven.bones[own].place;
        }
        placed[index] = {parent.turn * turn, parent.place + parent.turn.turn(step)};
    }
    return placed;
}

const Placed& of(const AllPlaced& placed, Bone bone) {
    return placed[static_cast<std::size_t>(bone)];
}

}  // namespace

void BoneFrames::write(const avatar::BodyPose& pose, const BodyShape& shape, const BodyPlace& place,
                       bool with_hands, std::span<Frame, kCount> frames) {
    using enum Bone;
    const auto to_world = about_y(place.turn());
    const auto frame = [&](const Placed& bone, const Vector3& rest) {
        return frame_of(to_world * bone.turn, place.feet + to_world.turn(bone.place) * place.scale, place.scale,
                        rest);
    };
    const auto placed = place_all(pose, shape, with_hands);
    for (std::size_t index = 0; index < placed.size(); ++index) {
        // Stiff fingers move as one with the hand, which comes before them.
        frames[index] = !with_hands && is_hand(index)
                            ? frames[parent_of(index)]
                            : frame(placed[index], shape.place(Skeleton::kBones.id_at(index)));
    }
    const SkirtBones::Rest rest{.hips = shape.place(Hips),
                                .top = (shape.place(LeftUpperLeg) + shape.place(RightUpperLeg)) * 0.5F,
                                .knees = (shape.place(LeftLowerLeg) + shape.place(RightLowerLeg)) * 0.5F};
    const auto skirt = SkirtBones::of(of(placed, Hips),
                                      {.left_thigh = of(placed, LeftUpperLeg).turn,
                                       .right_thigh = of(placed, RightUpperLeg).turn,
                                       .left_shin = of(placed, LeftLowerLeg).turn,
                                       .right_shin = of(placed, RightLowerLeg).turn},
                                      rest);
    for (std::size_t i = 0; i < skirt.size(); ++i) {
        frames[placed.size() + i] = frame(skirt[i], rest.of(static_cast<avatar::HelperBone>(i)));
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
        is_hidden[index] = id == Bone::Neck || (Skeleton::kBones[id].parent && is_hidden[parent_of(index)]);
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
    return of(place_all(pose, shape, true), bone).place;
}

}  // namespace vw::client
