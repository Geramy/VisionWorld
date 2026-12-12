#include <VWClientCore/Body/BoneFrames.hpp>

namespace vw::client {

using namespace body;
using avatar::Bone;
using avatar::BodyPart;
using avatar::Skeleton;

namespace {

struct Placed {
    Rotation turn;
    Vector3 place;
};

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

/// Without the fingers unless `with_hands`.
template <typename Use>
void for_each_bone(const avatar::BodyPose& pose, const BodyShape& shape, bool with_hands, Use use) {
    const Driven driven{pose};
    std::array<Placed, BoneFrames::kCount> placed;
    for (std::size_t index = 0; index < placed.size(); ++index) {
        if (!with_hands && is_hand(index)) {
            continue;
        }
        const auto id = Skeleton::kBones.id_at(index);
        const auto& record = Skeleton::kBones[id];
        if (!record.parent) {
            placed[index] = {pose.rotation(id), pose.hips() * shape.leg_length()};
        } else {
            const auto& parent = placed[static_cast<std::size_t>(*record.parent)];
            auto step = shape.between(*record.parent, id);
            auto turn = pose.rotation(id);
            if (const auto own = index - Driven::kFirst; own < driven.bones.size()) {
                turn = turn * driven.bones[own].turn;
                step = step + driven.bones[own].place;
            }
            placed[index] = {parent.turn * turn, parent.place + parent.turn.turn(step)};
        }
        use(index, placed[index]);
    }
}

}  // namespace

void BoneFrames::write(const avatar::BodyPose& pose, const BodyShape& shape, const BodyPlace& place,
                       bool with_hands, std::span<Frame, kCount> frames) {
    const auto to_world = about_y(place.turn());
    for_each_bone(pose, shape, with_hands, [&](std::size_t index, const Placed& bone) {
        frames[index] = frame_of(to_world * bone.turn, place.feet + to_world.turn(bone.place) * place.scale,
                                 place.scale, shape.place(Skeleton::kBones.id_at(index)));
    });
    // Stiff fingers move as one with the hand.
    for (std::size_t index = 0; !with_hands && index < frames.size(); ++index) {
        if (is_hand(index)) {
            frames[index] = frames[static_cast<std::size_t>(*Skeleton::kBones[Skeleton::kBones.id_at(index)].parent)];
        }
    }
}

Vector3 BoneFrames::place_of(Bone bone, const avatar::BodyPose& pose, const BodyShape& shape) {
    Vector3 found;
    for_each_bone(pose, shape, true, [&](std::size_t index, const Placed& placed) {
        if (index == static_cast<std::size_t>(bone)) {
            found = placed.place;
        }
    });
    return found;
}

}  // namespace vw::client
