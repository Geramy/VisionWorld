#include <VWClient/Performance/RouteHud.hpp>

#include <VWClient/Map/MapSettings.hpp>
#include <VWClient/Performance/RouteView.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <memory>

namespace vw::client {
namespace {

constexpr HoldRing kHalfFull{.progress = 0.5F};

/// About as large as a message of two lines.
std::shared_ptr<const SignPicture> make_sign() {
    auto picture = std::make_shared<SignPicture>();
    picture->width = 720;
    picture->height = 160;
    picture->metres_wide = 0.45F;
    picture->pixels.assign(picture->width * picture->height * 4, 200);
    return picture;
}

/// Players start with the small button, but the whole map is what costs time.
const PipelineFactory& with_whole_map(const PipelineFactory& factory) {
    MapSettings::set_folded(false);
    return factory;
}

void use_space(id<MTLRenderCommandEncoder> encoder, const VWFlatSpace& space) {
    [encoder setVertexBytes:&space length:sizeof(space) atIndex:VWBufferIndexFlatSpace];
}

}  // namespace

RouteHud::RouteHud(const PipelineFactory& factory, id<MTLDevice> device, EyeTargets::Size size)
    : size_(size),
      map_(with_whole_map(factory)),
      large_map_(factory, device),
      sign_(factory, device, {.name = "sign", .point = HudPoint::BottomCenter}, news_),
      ring_(factory) {
    news_.publish(make_sign());
}

void RouteHud::prepare(id<MTLCommandBuffer> commands, const RouteStop& stop,
                       const VWSceneUniforms& uniforms, std::span<const AvatarPose> people,
                       const TerrainPass& terrain) {
    constexpr double kFrameSeconds = 1.0 / 90.0;
    const auto world_from_head = RouteView::world_from_head(stop);
    auto world_from_room = matrix_identity_float4x4;
    world_from_room.columns[3] = {stop.x, RouteView::ground_height(stop), stop.z, 1};
    room_from_head_ = simd_mul(simd_inverse(world_from_room), world_from_head);
    hud_.begin_frame(room_from_head_, shown_at_ += kFrameSeconds);

    RoomPlacement room;
    room.put({}, stop.x, stop.z);
    room.set_height(RouteView::ground_height(stop));
    const auto origin = moved_by({}, {uniforms.ground_offset.x, 0, uniforms.ground_offset.y});
    LargeMap large_map;
    if (stop.has_large_map) {
        large_map.open(hud_.head(), moved_by(origin, {stop.x, 0, stop.z}));
    }
    const WorldGround ground;
    SpeechBoard silence;
    const WorldMoment world{.room = room,
                            .edges_darkened = 0.0F,
                            .others = people,
                            .speech = silence,
                            .ground = ground,
                            .clouds = uniforms.clouds,
                            .origin = origin,
                            .darkness = 0.0F,
                            .large_map = {large_map, nullptr, nullptr, std::nullopt}};
    const MapMoment moment{world, world_from_room, room_from_head_, uniforms.ground_offset};
    map_.prepare(commands, moment, terrain, hud_);
    large_map_.prepare(commands, moment, terrain, map_.land());
}

void RouteHud::encode(id<MTLRenderCommandEncoder> encoder, const RouteStop& stop) {
    auto room = space();
    const auto head_from_room = simd_inverse(room_from_head_);
    for (auto& clip_from_space : room.clip_from_space) {
        clip_from_space = simd_mul(clip_from_space, head_from_room);
    }
    room.is_view = 0;
    use_space(encoder, room);
    if (stop.has_large_map) {
        large_map_.encode(encoder);
    }
    use_space(encoder, space());
    map_.encode(encoder);
    sign_.encode(encoder, hud_);
    ring_.encode_in_view(encoder, kHalfFull, hud_);
}

/// As FlatSpaces::view, for the route's eyes.
VWFlatSpace RouteHud::space() const {
    return {.clip_from_space = {simd_mul(RouteView::projection(size_), simd_inverse(RouteView::head_from_eye(0))),
                                simd_mul(RouteView::projection(size_), simd_inverse(RouteView::head_from_eye(1)))},
            .is_view = 1};
}

}  // namespace vw::client
