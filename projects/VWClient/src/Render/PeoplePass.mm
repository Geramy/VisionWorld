#include <VWClient/Render/PeoplePass.hpp>

#include <VWClient/Comfort/ComfortSettings.hpp>

#include <VWClient/Render/SceneUniformRing.hpp>
#include <VWClientCore/Body/BoneFrames.hpp>
#include <VWClientCore/Body/JointShapes.hpp>

#include <algorithm>
#include <limits>

namespace vw::client {
namespace {

static_assert(sizeof(BoneFrames::Frame) == sizeof(VWPersonBone) && BoneFrames::kCount == VWPeopleBones);
static_assert(PersonFile::kShapes == VWPeopleShapes);

/// People whose faces move and whose joints keep their form. The others are too far away.
constexpr std::size_t kMaxShaped = 64;
constexpr std::size_t kLastLevelWithShapes = 1;
constexpr std::size_t kLastLevelWithHands = 1;

/// Enough not to walk into them.
constexpr auto kBlockedPresence = 0.2F;

constexpr std::size_t kPersonBytes = sizeof(VWPerson) * PeoplePass::kMaxPeople;
constexpr std::size_t kBoneBytes = sizeof(VWPersonBone) * VWPeopleBones * PeoplePass::kMaxPeople;
constexpr std::size_t kShapeBytes = sizeof(float) * VWPeopleShapes * kMaxShaped;

id<MTLBuffer> make_ring(id<MTLDevice> device, std::size_t bytes) {
    return [device newBufferWithLength:bytes * SceneUniformRing::kFramesInFlight
                               options:MTLResourceStorageModeShared];
}

template <typename T>
T* at(id<MTLBuffer> buffer, std::size_t bytes) {
    return reinterpret_cast<T*>(static_cast<std::byte*>(buffer.contents) + bytes);
}

void write_shapes(const avatar::BodyPose& pose, float* shares) {
    for (std::size_t shape = 0; shape < avatar::Skeleton::kFaceShapes.size(); ++shape) {
        *shares++ = pose.face(avatar::Skeleton::kFaceShapes.id_at(shape));
    }
    std::ranges::copy(JointShapes::of(pose), shares);
}

/// From the eye to the nearest part of somebody, for a life-size person.
float metres_to(const VWAvatar& avatar, simd_float3 eye) {
    const auto up = std::clamp(eye.y - avatar.position.y, 0.0F, avatar::Skeleton::kEyeHeightMetres * avatar.scale);
    return simd_distance(avatar.position + simd_float3{0, up, 0}, eye) / avatar.scale;
}

/// From the eye to the nearest of their face and hands, in the same way. Others decide where
/// these are, so nothing keeps them from coming to the player's own face.
float metres_to_reach(const Crowd::Person& person, simd_float3 eye) {
    auto nearest = std::numeric_limits<float>::max();
    const auto look_at = [&](const avatar::Vector3& part) {
        nearest = std::min(nearest, body::length(part - person.place.to_body({eye.x, eye.y, eye.z})));
    };
    look_at(person.tracked->eyes);
    for (const auto& hand : {person.tracked->left, person.tracked->right}) {
        if (hand) {
            look_at(hand->wrist);
        }
    }
    return nearest;
}

bool may_see(const ViewBounds& bounds, const Crowd::Person& person) {
    const auto& feet = person.place.feet;
    const auto size = person.place.scale;
    const simd_float3 centre{feet.x, feet.y, feet.z};
    return bounds.may_see(centre - simd_float3{0.9F, 0.3F, 0.9F} * size,
                          centre + simd_float3{0.9F, 2.1F, 0.9F} * size);
}

}  // namespace

PeoplePass::PeoplePass(const PipelineFactory& factory, id<MTLDevice> device, NSURL* folder)
    : solid_(factory.make_pipeline(@"person_vertex", @"person_fragment", Blending::Opaque)),
      cut_(factory.make_pipeline(@"person_vertex", @"person_cut_fragment", Blending::Opaque)),
      soft_(factory.make_pipeline(@"person_vertex", @"person_soft_fragment", Blending::Transparent)),
      write_depth_(factory.make_depth_state(DepthUse::TestAndWrite)),
      test_depth_(factory.make_depth_state(DepthUse::TestOnly)),
      persons_(make_ring(device, kPersonBytes)),
      bones_(make_ring(device, kBoneBytes)),
      shapes_(make_ring(device, kShapeBytes)),
      sunlight_(device, factory.library()),
      shelf_(device, factory.library(), folder) {}

float PeoplePass::seconds_until(double shown_at) {
    constexpr double kLongestSeconds = 0.1;
    const auto seconds = std::clamp(shown_at - shown_at_, 0.0, kLongestSeconds);
    shown_at_ = shown_at;
    return static_cast<float>(seconds);
}

void PeoplePass::gather(std::span<const PlacedAvatar> people, simd_float3 eye, const ViewBounds& bounds) {
    space_ = ComfortSettings::personal_space();
    people_.clear();
    models_.clear();
    bodies_.clear();
    looks_.clear();
    presences_.clear();
    tops_.assign(std::min(people.size(), kMaxPeople), std::nullopt);
    for (const auto& person : people.first(std::min(people.size(), kMaxPeople))) {
        const auto& avatar = person.avatar;
        const auto& model = shelf_.model_of(person.player, person.look.get());
        const auto& body = model.body_or(person.body.get());
        const auto has_own = &body != &model.body_or(nullptr);
        const auto build = has_own || person.look == nullptr ? Build{} : model.build_of(*person.look);
        models_.push_back(&model);
        bodies_.push_back(&body);
        people_.push_back({.player = person.player,
                           .place = {.feet = {avatar.position.x, avatar.position.y, avatar.position.z},
                                     .yaw = avatar.yaw,
                                     .scale = avatar.scale * model.scale() * build.taller},
                           .metres_up = avatar.metres_up,
                           .metres_away = person.is_own ? 0.0F : metres_to(avatar, eye),
                           .shape = &body.shape(),
                           .is_on_show = person.is_own || person.turned,
                           .tracked = person.tracked ? &*person.tracked : nullptr});
        looks_.push_back({person.look.get(), person.turned.value_or(0.0F), !person.is_own, build.broader});
        auto& added = people_.back();
        auto presence = added.is_on_show ? 1.0F : space_.presence_at(added.metres_away);
        if (!added.is_on_show && added.tracked != nullptr) {
            presence = std::min(presence, space_.presence_beside(metres_to_reach(added, eye)));
        }
        presences_.push_back(person.is_blocked ? std::min(presence, kBlockedPresence) : presence);
        added.is_in_view = presence > 0.0F && may_see(bounds, added);
    }
}

void PeoplePass::form_groups() {
    // A body of one's own may be gone by now.
    std::erase_if(groups_, [](const Group& group) { return group.body != &group.model->body_or(nullptr); });
    for (auto& group : groups_) {
        group.people.clear();
    }
    for (std::size_t i = 0; i < people_.size(); ++i) {
        if (!people_[i].is_in_view) {
            continue;
        }
        const auto level = std::min(crowd_.detail(i).now, models_[i]->level_count() - 1);
        const bool is_fading = presences_[i] < 1.0F;
        const bool has_head = looks_[i].has_head;
        auto group = std::ranges::find_if(groups_, [&](const Group& other) {
            return other.body == bodies_[i] && other.level == level && other.is_fading == is_fading &&
                   other.has_head == has_head;
        });
        if (group == groups_.end()) {
            groups_.push_back({models_[i], bodies_[i], level, is_fading, has_head, {}});
            group = std::prev(groups_.end());
        }
        group->people.push_back(i);
    }
}

void PeoplePass::prepare(id<MTLCommandBuffer> commands, const VWSceneUniforms& scene, std::size_t slot) {
    slot_ = slot;
    form_groups();
    const auto count = write(slot);
    sunlight_.update(commands, persons_, slot * kPersonBytes, count, scene);
}

std::size_t PeoplePass::write(std::size_t slot) {
    auto* const persons = at<VWPerson>(persons_, slot * kPersonBytes);
    auto* const bones = at<BoneFrames::Frame>(bones_, slot * kBoneBytes);
    auto* const shapes = at<float>(shapes_, slot * kShapeBytes);
    std::size_t number = 0;
    std::size_t shaped = 0;
    for (auto& group : groups_) {
        group.first = number;
        for (const auto index : group.people) {
            const auto& person = people_[index];
            const auto& pose = crowd_.pose(index);
            auto& out = persons[number];
            out = {.place = {person.place.feet.x, person.place.feet.y, person.place.feet.z},
                   .first_bone = static_cast<unsigned int>(number * VWPeopleBones),
                   .first_shape = static_cast<unsigned int>(std::min(shaped, kMaxShaped - 1) * VWPeopleShapes),
                   .presence = presences_[index],
                   .dyes = {},
                   .growth = {}};
            if (const auto* look = looks_[index].look) {
                models_[index]->dye(out, *look);
            } else {
                models_[index]->dye(out, shelf_.outfit_of(person.player));
            }
            auto place = person.place;
            place.yaw += looks_[index].turned;
            const std::span<BoneFrames::Frame, VWPeopleBones> frames{bones + number * VWPeopleBones, VWPeopleBones};
            BoneFrames::write(pose, *person.shape, place, group.level <= kLastLevelWithHands, frames);
            const auto top = frames[static_cast<std::size_t>(avatar::Bone::Head)].place_of(group.body->top());
            tops_[index] = simd_float3{top.x, top.y, top.z};
            if (looks_[index].broader != 1.0F) {
                BoneFrames::broaden(place.feet, looks_[index].broader, frames);
            }
            if (!looks_[index].has_head) {
                BoneFrames::hide_head(*person.shape, frames);
            }
            if (group.level <= kLastLevelWithShapes && shaped < kMaxShaped) {
                write_shapes(pose, shapes + shaped * VWPeopleShapes);
                ++shaped;
            }
            ++number;
        }
    }
    return number;
}

void PeoplePass::encode(id<MTLRenderCommandEncoder> encoder) const {
    [encoder setVertexBuffer:persons_ offset:slot_ * kPersonBytes atIndex:VWPeopleBufferPeople];
    [encoder setVertexBuffer:bones_ offset:slot_ * kBoneBytes atIndex:VWPeopleBufferBones];
    [encoder setVertexBuffer:shapes_ offset:slot_ * kShapeBytes atIndex:VWPeopleBufferShapes];
    sunlight_.bind(encoder);
    shelf_.bind_pictures(encoder);

    // Their triangles run the other way round than those of the world.
    [encoder setFrontFacingWinding:MTLWindingCounterClockwise];
    [encoder setDepthStencilState:write_depth_];
    draw(encoder, solid_, PersonModel::Part::Solid, false);
    draw(encoder, cut_, PersonModel::Part::Cut, false);
    draw(encoder, cut_, PersonModel::Part::Solid, true);
    draw(encoder, cut_, PersonModel::Part::Cut, true);
    [encoder setDepthStencilState:test_depth_];
    draw(encoder, soft_, PersonModel::Part::Soft, false);
    draw(encoder, soft_, PersonModel::Part::Soft, true);
    [encoder setFrontFacingWinding:MTLWindingClockwise];
}

void PeoplePass::draw(id<MTLRenderCommandEncoder> encoder, id<MTLRenderPipelineState> pipeline,
                      PersonModel::Part part, bool is_fading) const {
    [encoder setRenderPipelineState:pipeline];
    for (const auto& group : groups_) {
        if (group.people.empty() || group.is_fading != is_fading ||
            (!group.has_head && part != PersonModel::Part::Solid)) {
            continue;
        }
        group.model->bind(encoder);
        group.model->bind_level(encoder, *group.body, group.level, group.level <= kLastLevelWithShapes);
        group.model->draw(encoder, group.level, part, group.first, group.people.size());
    }
}

}  // namespace vw::client
