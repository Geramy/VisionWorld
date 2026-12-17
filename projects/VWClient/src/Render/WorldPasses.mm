#include <VWClient/Render/WorldPasses.hpp>

#include <VWClient/Graphics/GraphicsSettings.hpp>
#include <VWClient/Hud/FlatSpaces.hpp>
#include <VWClient/Render/FarDepth.h>
#include <VWClient/Render/ShadowMapPass.hpp>

#include <algorithm>
#include <span>
#include <utility>

namespace vw::client {
namespace {

/// Takes a point in the player's room to its place in the world.
simd_float4x4 world_from(const RoomPlacement& room) {
    auto world_from_room = simd_matrix4x4(simd_quaternion(room.yaw(), simd_float3{0, 1, 0}));
    world_from_room.columns[3] = {room.x(), room.height(), room.z(), 1.0F};
    return world_from_room;
}

RoundTarget moved(const RoundTarget& thing, const simd_float4x4& to) {
    const auto move = [&](const wire::Vec3& from, float w) {
        const auto there = simd_mul(to, simd_float4{from.x(), from.y(), from.z(), w});
        return wire::Vec3{there.x, there.y, there.z};
    };
    return {move(thing.centre, 1), move(thing.right, 0), move(thing.up, 0)};
}

}  // namespace

WorldPasses::WorldPasses(const PipelineFactory& factory, id<MTLDevice> device, SignNews& sign,
                         OptionsLink& options)
    : memory_(device),
      ground_textures_(device),
      scene_(factory, device),
      loom_(factory, device),
      metal_rt_(factory, device),
      waypoints_(factory, device),
      edge_shade_(factory),
      map_(factory),
      large_map_(factory, device),
      sign_(factory, device,
            {.name = "trouble", .point = HudPoint::BottomCenter, .wakes_row = true, .always_shown = true},
            sign),
      clock_sign_(factory, device, {.name = "clock", .point = HudPoint::TopLeft, .is_in_row = true}, clock_.news()),
      hold_ring_(factory),
      side_buttons_(factory, device),
      microphone_(factory, device),
      options_(factory, device, options) {}

void WorldPasses::draw(id<MTLCommandBuffer> commands, const EyePicture& picture,
                       const simd_float4x4& room_from_head, const WorldMoment& moment) {
    const auto world_from_room = world_from(moment.room);
    const auto world_from_head = simd_mul(world_from_room, room_from_head);
    const auto graphics = GraphicsSettings::now();
    auto uniforms = make_uniforms(picture, world_from_head, moment);
    uniforms.ground_blur = graphics.ground_blur();
    uniforms.shadow_from_world = ShadowMapPass::light_matrix(uniforms.middle_eye, uniforms.sun_direction);
    uniforms.shadow_strength = graphics.has_shadows() ? 1.0F : 0.0F;

    const ViewBounds bounds{{uniforms.views, picture.eye_count}};
    const ScenePasses::Scene scene{
        .people = moment.others,
        .ground = moment.ground,
        .ground_textures = ground_textures_,
        .speech = &moment.speech,
        .own_figure = moment.own_figure ? &*moment.own_figure : nullptr,
        .own_body = moment.own_body ? &*moment.own_body : nullptr,
        .borders = moment.options ? moment.options->borders : LandBorders::Steps{},
        .goal_mark = moment.goal_mark,
        .things = moment.things,
        .loose = moment.loose,
        .models = moment.models,
        .anims = moment.anims,
        .meshes = moment.meshes,
        .anim_time_sec = moment.anim_time_sec,
        .skins = moment.skins,
        .in_the_way = moment.in_the_way,
        .preview = moment.preview ? &*moment.preview : nullptr,
        .scene = moment.scene,
        .parts = moment.shows_world() ? moment.parts : FrameParts::none(),
        .painted = moment.painted,
        .graphics = graphics};
    const ScenePasses::Sight sight{.uniforms = uniforms,
                                   .bounds = bounds,
                                   .world_from_head = world_from_head,
                                   .eye = world_from_head.columns[3].xyz,
                                   .pixels_high = static_cast<float>(picture.eyes[0].viewport.height),
                                   .eye_count = picture.eye_count,
                                   .memory = memory_,
                                   .shown_at = picture.shown_at};
    prepare_hud(commands, {moment, world_from_room, room_from_head, uniforms.ground_offset},
                picture.shown_at);
    const bool use_loom = moment.shows_world() && GraphicsSettings::use_loom_renderer() &&
                          loom_.render(commands, picture, world_from_head, moment, uniforms);
    const bool use_metal_rt = !use_loom && moment.shows_world() && GraphicsSettings::use_metal_rt_renderer() &&
                              metal_rt_.render(commands, picture, world_from_head, moment, uniforms, ground_textures_);
    if (!use_loom && !use_metal_rt) {
        scene_.prepare(commands, scene, sight);
    }

    MTLRenderPassDescriptor* pass = picture.make_pass();
    // A headset shows what is infinitely far as a hole.
    pass.depthAttachment.clearDepth = moment.shows_world() ? 0.0F : VW_FAR_DEPTH;
    id<MTLRenderCommandEncoder> encoder = [commands renderCommandEncoderWithDescriptor:pass];
    picture.set_views(encoder);
    memory_.write(std::span{&std::as_const(uniforms), 1}).bind(encoder, VWBufferIndexScene);
    cover_plates(world_from_room);
    if (moment.shows_world()) {
        if (use_loom) {
            loom_.encode(encoder);
        } else if (use_metal_rt) {
            metal_rt_.encode(encoder);
        } else {
            scene_.encode(encoder, scene, sight, plate_cover_);
        }
        waypoints_.encode(encoder, moment.waypoints, world_from_head);
    }
    edge_shade_.encode(encoder, -world_from_head.columns[2].xyz,
                       moment.edges_darkened, moment.darkness);
    if (moment.parts.has(FramePart::Hud)) {
        encode_hud(encoder, picture, room_from_head, moment);
    }
    [encoder endEncoding];
    if (use_loom) {
        loom_.after_encode(commands);
    }
}

void WorldPasses::prepare_hud(id<MTLCommandBuffer> commands, const MapMoment& moment,
                              double shown_at) {
    const bool is_replaced = moment.world.large_map.is_open();
    hud_.begin_frame(moment.room_from_head, shown_at);
    clock_.update();
    using Shown = SideButtonsPass::Shown;
    // Options often hang where the row is.
    side_buttons_.prepare(hud_, moment.world.buttons,
                          is_replaced            ? Shown::No
                          : moment.world.options ? Shown::KeepsPlace
                                                 : Shown::Yes);
    microphone_.prepare(hud_, moment.world.microphone, is_replaced || moment.world.options);
    const auto places = side_buttons_.places();
    button_places_.assign(places.begin(), places.end());
    button_places_.push_back(microphone_.place());
    // Pinches name what they began on by this; see GazeAreas. 0 would end the app, and 1 is the map.
    std::uint64_t area = 2;
    for (auto& place : button_places_) {
        if (place) {
            place->area = area;
        }
        ++area;
    }
    map_.prepare(commands, moment, scene_.built_in(), hud_);
    large_map_.prepare(commands, moment, scene_.built_in(), map_.land());
}

void WorldPasses::encode_hud(id<MTLRenderCommandEncoder> encoder, const EyePicture& picture,
                             const simd_float4x4& room_from_head, const WorldMoment& moment) {
    if (moment.options) {
        // Nothing may hide what someone is choosing from.
        FlatSpaces::bind(encoder, FlatSpaces::view(picture));
        sign_.encode(encoder, hud_);
    }
    FlatSpaces::bind(encoder, FlatSpaces::room(picture, room_from_head));
    large_map_.encode(encoder);
    hold_ring_.encode_in_room(encoder, moment.hold);
    options_.encode(encoder, moment.options);
    FlatSpaces::bind(encoder, FlatSpaces::view(picture));
    map_.encode(encoder);
    side_buttons_.encode(encoder, hud_, moment.buttons);
    microphone_.encode(encoder, hud_, moment.microphone);
    clock_sign_.encode(encoder, hud_);
    if (!moment.options) {
        sign_.encode(encoder, hud_);
    }
    hold_ring_.encode_in_view(encoder, moment.hold, hud_);
}

void WorldPasses::cover_plates(const simd_float4x4& world_from_room) {
    plate_cover_.clear();
    const auto add = [&](const std::optional<RoundTarget>& thing) {
        if (thing) {
            plate_cover_.add(moved(*thing, world_from_room));
        }
    };
    add(map_.target(hud_));
    std::ranges::for_each(button_places_, add);
}

VWSceneUniforms WorldPasses::make_uniforms(const EyePicture& picture,
                                           const simd_float4x4& world_from_head,
                                           const WorldMoment& moment) const {
    const std::chrono::duration<float> running = std::chrono::steady_clock::now() - started_at_;

    VWSceneUniforms uniforms{};
    uniforms.sun_direction = simd_normalize(simd_float3{0.45F, 0.55F, -0.35F});
    uniforms.sea_level = moment.ground.sea_level();
    uniforms.time_seconds = running.count();
    uniforms.clouds = moment.clouds;
    const auto in_pattern = [](double metres) {
        constexpr double kPeriod = VWGroundPeriodMetres;
        return static_cast<float>(metres - std::floor(metres / kPeriod) * kPeriod);
    };
    uniforms.ground_offset = {in_pattern(moment.scene.begins().east), in_pattern(moment.scene.begins().south)};

    for (std::size_t i = 0; i < picture.eye_count; ++i) {
        const auto& eye = picture.eyes[i];
        const auto world_from_eye = simd_mul(world_from_head, eye.head_from_eye);
        auto& view = uniforms.views[i];
        view.projection_from_world = simd_mul(eye.clip_from_eye, simd_inverse(world_from_eye));
        view.world_from_clip = simd_inverse(view.projection_from_world);
        view.eye_position = world_from_eye.columns[3].xyz;
        uniforms.middle_eye += view.eye_position / static_cast<float>(picture.eye_count);
    }
    return uniforms;
}

}  // namespace vw::client
