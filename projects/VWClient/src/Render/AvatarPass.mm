#include <VWClient/Render/AvatarPass.hpp>

#include <VWClient/Graphics/GraphicsSettings.hpp>
#include <VWShared/Movement/StandingHeight.hpp>

#include <algorithm>
#include <iterator>
#include <limits>
#include <utility>

namespace vw::client {
namespace {

/// Mixes the bits, because neighbours often have consecutive ids.
std::uint32_t look_of(PlayerId player) {
    return static_cast<std::uint32_t>(
        (static_cast<std::uint64_t>(player) * 0x9E37'79B9'7F4A'7C15ULL) >> 32);
}

NSURL* people_folder() {
    return [NSBundle.mainBundle.resourceURL URLByAppendingPathComponent:@"people"];
}

}  // namespace

AvatarPass::AvatarPass(const PipelineFactory& factory, id<MTLDevice> device)
    : figure_pipeline_(
          factory.make_pipeline(@"avatar_vertex", @"avatar_fragment", Blending::Opaque)),
      companion_pipeline_(
          factory.make_pipeline(@"lemon_bot_vertex", @"lemon_bot_fragment", Blending::Opaque)),
      shadow_pipeline_(factory.make_pipeline(@"avatar_shadow_vertex", @"avatar_shadow_fragment",
                                             Blending::Transparent)),
      figure_depth_(factory.make_depth_state(DepthUse::TestAndWrite)),
      shadow_depth_(factory.make_depth_state(DepthUse::OnGround)),
      levels_{FigureLevel{device, 0.02F, 8.0F}, FigureLevel{device, 0.04F, 30.0F},
              FigureLevel{device, 0.06F, std::numeric_limits<float>::infinity()}},
      people_(factory, device,
              {.folder = people_folder(),
               .largest = static_cast<NSUInteger>(GraphicsSettings::now().person_picture()),
               .brings_all_clothes = false}),
      workshop_(device, people_folder()),
      skins_(device, factory.library(), people_.shelf(), people_folder()) {}

void AvatarPass::prepare(id<MTLCommandBuffer> commands, std::span<const AvatarPose> poses,
                         const WorldGround& ground, const Moment& moment) {
    has_shadows_ = moment.graphics.has_shadows();
    if (const auto move = scene_.follow(ground.scene().scene())) {
        people_.carry(*move);
    }
    // They may come in between this and encode().
    has_people_ = people_.is_ready();
    has_body_ = has_people_ && moment.body != nullptr;
    place(poses, ground, moment);
    const auto avatars = moment.memory.take<VWAvatar>(placed_.size());
    avatars_ = avatars.place;
    std::ranges::transform(placed_, avatars.values.begin(), &PlacedAvatar::avatar);
    if (has_people_) {
        people_.choose(moment.graphics, moment.has_fine_details, moment.pixels_per_metre);
        skins_.follow(people_.shelf());
        dress_nearest(moment.skins);
        people_.advance(std::span{std::as_const(placed_)}, ground, moment.eye, moment.bounds,
                        moment.shown_at);
        people_.prepare(commands, moment.scene, moment.memory);
        for (std::size_t i = 0; i < placed_.size(); ++i) {
            placed_[i].top = people_.top_of(i).value_or(placed_[i].top);
        }
    }
}

void AvatarPass::encode(id<MTLRenderCommandEncoder> encoder, bool is_painted) const {
    if (placed_.empty()) {
        return;
    }
    avatars_.bind_to_vertices(encoder, VWBufferIndexAvatars);
    if (has_people_) {
        people_.encode(encoder, is_painted);
    } else {
        draw_figures(encoder);
    }
    draw_companions(encoder);
}

void AvatarPass::encode_soft(id<MTLRenderCommandEncoder> encoder, bool is_painted) const {
    if (has_people_ && !placed_.empty()) {
        people_.encode_soft(encoder, is_painted);
    }
}

void AvatarPass::place(std::span<const AvatarPose> poses, const WorldGround& ground,
                       const Moment& moment) {
    constexpr float kFigureMetres = 1.77F;
    unsorted_.clear();
    const auto add = [&](const AvatarPose& pose) -> PlacedAvatar& {
        const auto avatar = place_on_land(pose, ground, moment.things);
        auto& placed = unsorted_.emplace_back(avatar, simd_distance(avatar.position, moment.eye) / avatar.scale,
                                            avatar.position + simd_float3{0, kFigureMetres * avatar.scale, 0},
                                            pose.name, pose.player, pose.is_blocked, pose.look);
        placed.voice_level = pose.voice_level;
        placed.tracked = pose.tracked;
        return placed;
    };
    std::ranges::for_each(poses, add);
    if (moment.own != nullptr) {
        auto& own = add(moment.own->pose);
        own.look = moment.own->look;
        own.turned = moment.own->turned;
    }
    // Each is moved only once, as they are large.
    nearest_first_.clear();
    std::ranges::transform(unsorted_, std::back_inserter(nearest_first_), [](auto& placed) { return &placed; });
    std::ranges::sort(nearest_first_, {}, &PlacedAvatar::metres);
    nearest_first_.resize(std::min(nearest_first_.size(), kMaxAvatars - (has_body_ ? 1 : 0)));
    placed_.clear();
    std::ranges::transform(nearest_first_, std::back_inserter(placed_),
                           [](auto* placed) { return std::move(*placed); });
    if (has_body_) {
        place_body(*moment.body, ground, moment.things);
    }
}

/// The feet go to the ground, and head and hands stay where the player has them.
void AvatarPass::place_body(const OwnFigure& body, const WorldGround& ground,
                            const ThingsInTheWay* things) {
    PlacedAvatar own{.avatar = place_on_land(body.pose, ground, things),
                     .metres = 0.0F,
                     .player = body.pose.player,
                     .look = body.look,
                     .tracked = body.body,
                     .is_own = true};
    const auto up = body.pose.offset.y() - own.avatar.position.y;
    own.tracked->eyes.y += up;
    for (auto* hand : {&own.tracked->left, &own.tracked->right}) {
        if (*hand) {
            (*hand)->wrist.y += up;
        }
    }
    placed_.insert(placed_.begin(), std::move(own));
}

void AvatarPass::dress_nearest(const std::shared_ptr<ImportedSkins>& skins) {
    std::size_t dressed = 0;
    for (auto& person : placed_) {
        if (person.avatar.is_companion) {
            continue;
        }
        if (dressed == kMostOwnBodies) {
            break;
        }
        ++dressed;
        person.body = workshop_.body_of(person.player, person.look);
        person.skin = skins_.skin_of(person.player, person.look, skins);
    }
    workshop_.end_frame();
    skins_.end_frame();
}

/// Feet stand on the ground that is drawn, as the server's few reports a second would
/// have them sink into it on the way over a hill. Only a clear difference means that
/// someone jumps or swims. The built-in land has another shape, so there the server's
/// heights say nothing.
VWAvatar AvatarPass::place_on_land(const AvatarPose& pose, const WorldGround& ground,
                                   const ThingsInTheWay* things) {
    constexpr float kUnclearMetres = 0.1F;
    auto here = ground.at(pose.offset.x(), pose.offset.z());
    if (things != nullptr && here.is_known) {
        const auto top = things->floor_at(pose.offset, here.height, pose.scale);
        if (top && *top > here.height) {
            here.height = *top;
            here.rise_x = here.rise_z = 0.0F;
        }
    }
    auto metres_up = 0.0F;
    if (ground.server_land() != nullptr && here.is_known) {
        metres_up = std::max(pose.offset.y() - here.height - kUnclearMetres * pose.scale, 0.0F);
    }
    const auto feet = here.is_known ? here.height + metres_up : pose.offset.y();
    const auto lowest = ground.water_at(pose.offset.x(), pose.offset.z()) - kSwimmersDepthMetres;
    const auto height = std::max(feet, lowest);
    return {.position = {pose.offset.x(), height, pose.offset.z()},
            .ground_normal = simd_normalize(simd_float3{-here.rise_x, 1.0F, -here.rise_z}),
            .metres_up = here.is_known ? height - here.height : 0.0F,
            .yaw = pose.yaw,
            .scale = pose.scale,
            .stride = pose.stride,
            .speed = pose.metres_per_second,
            .look = look_of(pose.player),
            .is_companion = pose.companion != CompanionRole::None,
            .lemon_expression = pose.lemon_expression};
}

void AvatarPass::encode_shadows(id<MTLRenderCommandEncoder> encoder) const {
    if (!has_shadows_ || placed_.empty()) {
        return;
    }
    avatars_.bind_to_vertices(encoder, VWBufferIndexAvatars);
    [encoder setRenderPipelineState:shadow_pipeline_];
    [encoder setDepthStencilState:shadow_depth_];
    // Towards the eye, so the ground it lies on does not hide it.
    [encoder setDepthBias:16 slopeScale:2 clamp:0];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangle
                vertexStart:0
                vertexCount:6 * VWSpotBands
              instanceCount:placed_.size()];
    [encoder setDepthBias:0 slopeScale:0 clamp:0];
}

void AvatarPass::draw_figures(id<MTLRenderCommandEncoder> encoder) const {
    [encoder setRenderPipelineState:figure_pipeline_];
    [encoder setDepthStencilState:figure_depth_];
    auto first = placed_.begin();
    for (const auto& level : levels_) {
        const auto last =
            std::ranges::upper_bound(first, placed_.end(), level.up_to_metres, {}, &PlacedAvatar::metres);
        if (first == last) {
            continue;
        }
        [encoder setVertexBuffer:level.vertices offset:0 atIndex:VWBufferIndexVertices];
        [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                            indexCount:level.index_count
                             indexType:MTLIndexTypeUInt32
                           indexBuffer:level.indices
                     indexBufferOffset:0
                         instanceCount:static_cast<NSUInteger>(last - first)
                            baseVertex:0
                          baseInstance:static_cast<NSUInteger>(first - placed_.begin())];
        first = last;
    }
}

void AvatarPass::draw_companions(id<MTLRenderCommandEncoder> encoder) const {
    const auto is_companion = [](const PlacedAvatar& person) { return person.avatar.is_companion != 0; };
    auto from = std::ranges::find_if(placed_, is_companion);
    if (from == placed_.end()) {
        return;
    }
    [encoder setRenderPipelineState:companion_pipeline_];
    [encoder setDepthStencilState:figure_depth_];
    do {
        const auto to = std::find_if_not(from, placed_.end(), is_companion);
        [encoder drawPrimitives:MTLPrimitiveTypeTriangle
                    vertexStart:0
                    vertexCount:36 * VWLemonBotParts * VWLemonBotTiles * VWLemonBotTiles
                  instanceCount:static_cast<NSUInteger>(to - from)
                   baseInstance:static_cast<NSUInteger>(from - placed_.begin())];
        from = std::find_if(to, placed_.end(), is_companion);
    } while (from != placed_.end());
}

}  // namespace vw::client
