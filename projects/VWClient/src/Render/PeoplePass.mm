#include <VWClient/Render/PeoplePass.hpp>

#include <VWClient/Comfort/ComfortSettings.hpp>
#include <VWClient/Render/PersonSight.hpp>
#include <VWClientCore/Body/BoneFrames.hpp>
#include <VWClientCore/Body/JointShapes.hpp>

#include <algorithm>
#include <utility>

namespace vw::client {
namespace {

static_assert(sizeof(BoneFrames::Frame) == sizeof(VWPersonBone) && BoneFrames::kCount == VWPeopleBones);
static_assert(PersonFile::kShapes == VWPeopleShapes);

/// People whose faces move and whose joints keep their form. The others are too far away.
constexpr std::size_t kMaxShaped = 64;
constexpr std::size_t kLastLevelWithShapes = 1;
constexpr std::size_t kLastLevelWithHands = 1;

/// From here on the triangles cover so few pixels that nobody sees whether light is worked out
/// in between their corners.
constexpr auto kAfarMetres = 2.5F;

/// The finest light and relief cost the most, and from further away nobody sees them; the
/// shader fades them out towards the same distance.
constexpr auto kCloseUpMetres = VW_CLOSE_UP_METRES;

/// Enough not to walk into them.
constexpr auto kBlockedPresence = 0.2F;

constexpr std::size_t kPersonBytes = sizeof(VWPerson) * PeoplePass::kMaxPeople;

}  // namespace

PeoplePass::PeoplePass(const PipelineFactory& factory, id<MTLDevice> device, const PictureLibrary::Source& source)
    : solid_(factory.make_paintable(@"person_vertex", @"person_fragment", Blending::Opaque)),
      close_up_(factory.make_paintable(@"person_vertex", @"person_close_up_fragment", Blending::Opaque)),
      cut_(factory.make_paintable(@"person_vertex", @"person_cut_fragment", Blending::Opaque)),
      thick_(factory.make_paintable(@"person_vertex", @"person_thick_fragment", Blending::Opaque)),
      soft_(factory.make_paintable(@"person_vertex", @"person_soft_fragment", Blending::Transparent)),
      afar_(factory.make_paintable(@"person_afar_vertex", @"person_afar_fragment", Blending::Opaque)),
      afar_cut_(factory.make_paintable(@"person_afar_vertex", @"person_afar_cut_fragment", Blending::Opaque)),
      afar_soft_(factory.make_paintable(@"person_afar_vertex", @"person_afar_soft_fragment", Blending::Transparent)),
      write_depth_(factory.make_depth_state(DepthUse::TestAndWrite)),
      test_depth_(factory.make_depth_state(DepthUse::TestOnly)),
      sunlight_(device, factory.library()),
      shelf_(device, factory.library(), source),
      relief_(device, factory.library()) {
    std::ranges::generate(persons_, [&] {
        return [device newBufferWithLength:kPersonBytes options:MTLResourceStorageModeShared];
    });
}

float PeoplePass::seconds_until(double shown_at) {
    constexpr double kLongestSeconds = 0.1;
    return static_cast<float>(std::clamp(shown_at - std::exchange(shown_at_, shown_at), 0.0, kLongestSeconds));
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
        const auto& model = shelf_->model_of(person.player, person.look.get());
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
                           .metres_away = person.is_own ? 0.0F : PersonSight::metres_to(avatar, eye),
                           .shape = &body.shape(),
                           .is_on_show = person.is_own || person.turned,
                           .tracked = person.tracked ? &*person.tracked : nullptr});
        const auto* skin = person.skin != nullptr && person.skin->is_of(model) ? person.skin.get() : nullptr;
        looks_.push_back({person.look.get(), person.turned.value_or(0.0F), !person.is_own, build.broader, person.hangings, skin});
        auto& added = people_.back();
        auto presence = added.is_on_show ? 1.0F : space_.presence_at(added.metres_away);
        if (!added.is_on_show && added.tracked != nullptr) {
            presence = std::min(presence, space_.presence_beside(PersonSight::metres_to_reach(added, eye)));
        }
        presences_.push_back(person.is_blocked ? std::min(presence, kBlockedPresence) : presence);
        added.is_in_view = presence > 0.0F && PersonSight::may_see(bounds, added);
    }
}

void PeoplePass::form_groups() {
    // A body or skin of one's own may be gone by now.
    std::erase_if(groups_, [](const Group& group) {
        return group.skin != nullptr || group.body != &group.model->body_or(nullptr);
    });
    for (auto& group : groups_) {
        group.people.clear();
    }
    std::size_t others = 0;
    for (std::size_t i = 0; i < people_.size(); ++i) {
        if (!people_[i].is_in_view) {
            continue;
        }
        const auto level = std::min(crowd_.detail(i).now, models_[i]->level_count() - 1);
        const bool has_head = looks_[i].has_head;
        const auto finish = finish_of(i, level, others);
        others += has_head ? 1 : 0;
        auto group = std::ranges::find_if(groups_, [&](const Group& other) {
            return other.body == bodies_[i] && other.skin == looks_[i].skin && other.level == level &&
                   other.finish == finish && other.has_head == has_head;
        });
        if (group == groups_.end()) {
            groups_.push_back({models_[i], bodies_[i], looks_[i].skin, level, finish, has_head, {}});
            group = std::prev(groups_.end());
        }
        group->people.push_back(i);
    }
}

PeoplePass::Finish PeoplePass::finish_of(std::size_t person, std::size_t level, std::size_t others) const {
    if (presences_[person] < 1.0F) {
        return Finish::Fading;
    }
    if (level > 0 || people_[person].metres_away > kAfarMetres) {
        return Finish::Afar;
    }
    if (close_up_people_ == 0) {
        return Finish::Plain;
    }
    // The player's own hands are always near.
    const bool is_close = !looks_[person].has_head ||
                          (others < close_up_people_ && people_[person].metres_away < kCloseUpMetres);
    return is_close ? Finish::CloseUp : Finish::Plain;
}

void PeoplePass::prepare(id<MTLCommandBuffer> commands, const VWSceneUniforms& scene, FrameMemory& memory) {
    slot_ = memory.slot();
    form_groups();
    const auto count = write(memory);
    sunlight_.update(commands, persons_[slot_], count, scene);
}

std::size_t PeoplePass::write(FrameMemory& memory) {
    auto* const persons = static_cast<VWPerson*>(persons_[slot_].contents);
    const auto all_bones = memory.take<BoneFrames::Frame>(WornBones::count_of(bodies_));
    const auto all_shapes = memory.take<float>(std::min(people_.size(), kMaxShaped) * VWPeopleShapes);
    bones_ = all_bones.place;
    shapes_ = all_shapes.place;
    worn_bones_.clear();
    std::size_t first_bone = 0;
    std::size_t number = 0;
    std::size_t shaped = 0;
    for (auto& group : groups_) {
        group.first = number;
        for (const auto index : group.people) {
            const auto& person = people_[index];
            const auto& pose = crowd_.pose(index);
            auto& out = persons[number];
            out = {.place = {person.place.feet.x, person.place.feet.y, person.place.feet.z},
                   .first_bone = static_cast<unsigned int>(first_bone),
                   .first_shape = static_cast<unsigned int>(std::min(shaped, kMaxShaped - 1) * VWPeopleShapes),
                   .presence = presences_[index],
                   .dyes = {},
                   .growth = {}};
            if (const auto* look = looks_[index].look) {
                models_[index]->dye(out, *look, group.skin, group.level);
            } else {
                models_[index]->dye(out, shelf_->outfit_of(person.player));
            }
            auto place = person.place;
            place.yaw += looks_[index].turned;
            const std::span<BoneFrames::Frame, VWPeopleBones> frames{all_bones.values.data() + first_bone,
                                                                     VWPeopleBones};
            first_bone += WornBones::count_of(*group.body);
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
                JointShapes::write_after_face(pose, all_shapes.values.subspan(shaped * VWPeopleShapes).first<VWPeopleShapes>());
                ++shaped;
            }
            worn_bones_.add({person.player, group.body, looks_[index].hangings, frames.data()});
            ++number;
        }
    }
    worn_bones_.write();
    return number;
}

void PeoplePass::encode(id<MTLRenderCommandEncoder> encoder, bool is_painted, Share share) const {
    [encoder setVertexBuffer:persons_[slot_] offset:0 atIndex:VWPeopleBufferPeople];
    bones_.bind_to_vertices(encoder, VWPeopleBufferBones);
    shapes_.bind_to_vertices(encoder, VWPeopleBufferShapes);
    shelf_->bind_pictures(encoder);
    relief_.bind(encoder);

    // Their triangles run the other way round than those of the world.
    [encoder setFrontFacingWinding:MTLWindingCounterClockwise];
    [encoder setDepthStencilState:write_depth_];
    if (share == Share::All || share == Share::Solid) {
        draw(encoder, solid_.get(is_painted), PersonModel::Part::Solid, Finish::Plain);
        draw(encoder, close_up_.get(is_painted), PersonModel::Part::Solid, Finish::CloseUp);
        draw(encoder, afar_.get(is_painted), PersonModel::Part::Solid, Finish::Afar);
    }
    if (share == Share::All || share == Share::Cut) {
        draw(encoder, cut_.get(is_painted), PersonModel::Part::Cut, Finish::Plain);
        draw(encoder, thick_.get(is_painted), PersonModel::Part::Cut, Finish::CloseUp);
        draw(encoder, afar_cut_.get(is_painted), PersonModel::Part::Cut, Finish::Afar);
        draw(encoder, cut_.get(is_painted), PersonModel::Part::Solid, Finish::Fading);
        draw(encoder, cut_.get(is_painted), PersonModel::Part::Cut, Finish::Fading);
    }
    if (share == Share::All || share == Share::Soft) {
        [encoder setDepthStencilState:test_depth_];
        draw(encoder, soft_.get(is_painted), PersonModel::Part::Cut, Finish::CloseUp);
        for (const auto finish : {Finish::Plain, Finish::CloseUp, Finish::Fading}) {
            draw(encoder, soft_.get(is_painted), PersonModel::Part::Soft, finish);
        }
        draw(encoder, afar_soft_.get(is_painted), PersonModel::Part::Soft, Finish::Afar);
    }
    [encoder setFrontFacingWinding:MTLWindingClockwise];
}

void PeoplePass::draw(id<MTLRenderCommandEncoder> encoder, id<MTLRenderPipelineState> pipeline,
                      PersonModel::Part part, Finish finish) const {
    [encoder setRenderPipelineState:pipeline];
    for (const auto& group : groups_) {
        if (group.people.empty() || group.finish != finish ||
            (!group.has_head && part != PersonModel::Part::Solid)) {
            continue;
        }
        group.model->bind(encoder, group.skin);
        group.model->bind_level(encoder, *group.body, group.level, group.level <= kLastLevelWithShapes, group.skin);
        group.model->draw(encoder, *group.body, group.level, part, group.first, group.people.size());
    }
}

}  // namespace vw::client
