#include <VWClient/Render/WorldRenderer.hpp>

#include <VWClient/Hud/FlatSpaces.hpp>
#include <VWClient/Render/DrawableViews.hpp>
#include <VWClient/Render/FarDepth.h>

#include <algorithm>

namespace vw::client {
namespace {

/// Far is infinite. Nothing nearer than 10 cm is drawn.
constexpr simd_float2 kDepthRange{INFINITY, 0.1F};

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

double shown_at(cp_drawable_t drawable) {
    return cp_time_to_cf_time_interval(
        cp_frame_timing_get_presentation_time(cp_drawable_get_frame_timing(drawable)));
}

/// For all flat things that follow.
void use_space(id<MTLRenderCommandEncoder> encoder, const VWFlatSpace& space) {
    [encoder setVertexBytes:&space length:sizeof(space) atIndex:VWBufferIndexFlatSpace];
}

}  // namespace

WorldRenderer::WorldRenderer(cp_layer_renderer_t layer, id<MTLDevice> device, SignNews& sign,
                             OptionsLink& options)
    : queue_([device newCommandQueue]),
      pipelines_(layer, device),
      uniforms_(device),
      ground_textures_(device),
      clouds_(device, pipelines_.library()),
      ground_noise_(device, pipelines_.library()),
      terrain_(pipelines_, device, PreviewTerrain{}),
      land_(pipelines_, device),
      far_land_(pipelines_, device),
      avatars_(pipelines_, device),
      sky_(pipelines_),
      water_(pipelines_),
      names_(pipelines_, device),
      speech_(pipelines_, device),
      edge_shade_(pipelines_),
      map_(pipelines_),
      large_map_(pipelines_, device),
      sign_(pipelines_, device,
            {.name = "trouble", .point = HudPoint::BottomCenter, .always_shown = true}, sign),
      clock_sign_(pipelines_, device, {.name = "clock", .point = HudPoint::TopLeft}, clock_.news()),
      hold_ring_(pipelines_),
      side_buttons_(pipelines_, device),
      borders_(pipelines_, device),
      options_(pipelines_, device, options),
      gaze_areas_(pipelines_),
      capture_(device) {}

void WorldRenderer::draw(cp_drawable_t drawable, HeadTracker& head, const WorldMoment& moment,
                         FrameWatchers& watchers) {
    id<MTLCommandBuffer> commands = [queue_ commandBuffer];
    uniforms_.begin_frame(commands);

    cp_drawable_set_depth_range(drawable, kDepthRange);
    const auto world_from_room = world_from(moment.room);
    const auto room_from_head = head.place(drawable);
    const auto world_from_head = simd_mul(world_from_room, room_from_head);
    const auto uniforms = make_uniforms(drawable, world_from_head, moment);
    uniforms_.write(uniforms);
    clouds_.update(commands, uniforms.clouds);
    hud_.begin_frame(room_from_head, shown_at(drawable));
    hud_fit_.apply(hud_, drawable);
    clock_.update();
    const MapMoment map_moment{moment, world_from_room, room_from_head, uniforms.ground_offset};
    side_buttons_.prepare(hud_, moment.buttons, moment.large_map.is_open());
    map_.prepare(commands, map_moment, terrain_, hud_);
    large_map_.prepare(commands, map_moment, terrain_, map_.land());
    const ViewBounds bounds{{uniforms.views, DrawableViews::count(drawable)}};
    if (moment.shows_world()) {
        avatars_.prepare(commands, moment.others, moment.ground,
                         {.eye = world_from_head.columns[3].xyz,
                          .bounds = bounds,
                          .scene = uniforms,
                          .slot = uniforms_.slot(),
                          .shown_at = shown_at(drawable),
                          .own = moment.own_figure ? &*moment.own_figure : nullptr});
    }

    MTLRenderPassDescriptor* pass = DrawableViews::make_pass(drawable);
    pass.depthAttachment.clearDepth = moment.shows_world() ? 0.0F : VW_FAR_DEPTH;
    id<MTLRenderCommandEncoder> encoder = [commands renderCommandEncoderWithDescriptor:pass];
    DrawableViews::set(encoder, drawable);
    uniforms_.bind(encoder);
    cover_plates(world_from_room);
    if (moment.shows_world()) {
        draw_world(encoder, moment, world_from_head, bounds);
    }
    edge_shade_.encode(encoder, -world_from_head.columns[2].xyz, moment.edges_darkened, moment.darkness);
    use_space(encoder, FlatSpaces::room(drawable, room_from_head));
    large_map_.encode(encoder);
    hold_ring_.encode_in_room(encoder, moment.hold);
    options_.encode(encoder, moment.options);
    use_space(encoder, FlatSpaces::view(drawable));
    map_.encode(encoder);
    side_buttons_.encode(encoder, hud_, moment.buttons);
    clock_sign_.encode(encoder, hud_);
    sign_.encode(encoder, hud_);
    hold_ring_.encode_in_view(encoder, moment.hold, hud_);
    [encoder endEncoding];
    draw_gaze_areas(commands, drawable, moment, room_from_head);
    capture_.encode(commands, drawable);

    cp_drawable_encode_present(drawable, commands);
    watchers.watch(commands, cp_drawable_get_frame_timing(drawable));
    [commands commit];
}

void WorldRenderer::draw_world(id<MTLRenderCommandEncoder> encoder, const WorldMoment& moment,
                               const simd_float4x4& world_from_head, const ViewBounds& bounds) {
    ground_textures_.bind(encoder);
    clouds_.bind(encoder);
    ground_noise_.bind(encoder);
    if (const auto* land = moment.ground.server_land()) {
        const auto eye = world_from_head.columns[3].xyz;
        land_.encode(encoder, *land, eye, bounds);
        if (const auto* far = moment.ground.far_land()) {
            far_land_.encode(encoder, *far, *land, eye, bounds);
        }
    } else {
        terrain_.encode(encoder);
    }
    avatars_.encode(encoder);
    sky_.encode(encoder);
    water_.encode(encoder);
    if (const auto* land = moment.ground.server_land()) {
        water_.encode_rivers(encoder, *land, far_land_.shown(), bounds);
    }
    if (moment.options) {
        borders_.encode(encoder, moment.options->borders);
    }
    const PlateSight sight{world_from_head, bounds, plate_cover_, uniforms_.slot()};
    speech_.place(avatars_.placed(), moment.speech, sight);
    names_.encode(encoder, avatars_.placed(), sight);
    speech_.encode(encoder, sight.slot);
}

void WorldRenderer::cover_plates(const simd_float4x4& world_from_room) {
    plate_cover_.clear();
    const auto add = [&](const std::optional<RoundTarget>& thing) {
        if (thing) {
            plate_cover_.add(moved(*thing, world_from_room));
        }
    };
    add(map_.target(hud_));
    std::ranges::for_each(side_buttons_.places(), add);
}

VWSceneUniforms WorldRenderer::make_uniforms(cp_drawable_t drawable,
                                             const simd_float4x4& world_from_head,
                                             const WorldMoment& moment) const {
    const std::chrono::duration<float> running = std::chrono::steady_clock::now() - started_at_;

    VWSceneUniforms uniforms{};
    uniforms.sun_direction = simd_normalize(simd_float3{0.45F, 0.55F, -0.35F});
    uniforms.sea_level = moment.ground.sea_level();
    uniforms.time_seconds = running.count();
    uniforms.clouds = moment.clouds;
    uniforms.ground_offset = {moment.origin.local().x(), moment.origin.local().z()};

    for (std::size_t i = 0; i < DrawableViews::count(drawable); ++i) {
        const auto world_from_eye =
            simd_mul(world_from_head, cp_view_get_transform(cp_drawable_get_view(drawable, i)));
        const auto projection =
            cp_drawable_compute_projection(drawable, cp_axis_direction_convention_right_up_back, i);
        auto& view = uniforms.views[i];
        view.projection_from_world = simd_mul(projection, simd_inverse(world_from_eye));
        view.world_from_clip = simd_inverse(view.projection_from_world);
        view.eye_position = world_from_eye.columns[3].xyz;
    }
    return uniforms;
}

void WorldRenderer::draw_gaze_areas(id<MTLCommandBuffer> commands, cp_drawable_t drawable,
                                    const WorldMoment& moment,
                                    const simd_float4x4& room_from_head) {
    if (!gaze_areas_.is_supported()) {
        return;
    }
    gaze_areas_.begin_frame(drawable);
    options_.add_rows(gaze_areas_, moment.options);
    if (gaze_areas_.empty()) {
        return;
    }
    id<MTLRenderCommandEncoder> encoder = [commands
        renderCommandEncoderWithDescriptor:gaze_areas_.make_pass(DrawableViews::make_pass(drawable))];
    DrawableViews::set(encoder, drawable);
    use_space(encoder, FlatSpaces::room(drawable, room_from_head));
    gaze_areas_.encode(encoder);
    [encoder endEncoding];
}

}  // namespace vw::client
