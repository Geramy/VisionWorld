#include <VWFrameTimes/Check/FarView.hpp>

#include <VWClient/Performance/RouteView.hpp>

namespace vw::frame_times {

using client::FramePart;
using client::FrameParts;
using client::RouteStop;
using client::RouteView;

FarView::FarView(id<MTLDevice> device, id<MTLLibrary> library, NSURL* textures, client::EyeTargets::Size size)
    : queue_([device newCommandQueue]),
      size_(size),
      targets_(device, size),
      pipelines_(device, library, client::EyeTargets::formats()),
      textures_(device, textures),
      memory_(device),
      scene_(pipelines_, device),
      far_land_(pipelines_, device) {}

VWSceneUniforms FarView::uniforms(const Head& head) const {
    RouteStop stop{};
    stop.yaw = head.yaw;
    stop.pitch = head.pitch;
    auto uniforms = RouteView::uniforms(stop, FrameParts::all(), size_);
    uniforms.sea_level = kSeaLevelMetres;
    uniforms.ground_blur = 1.0F;
    uniforms.middle_eye = head.place;
    auto world_from_head = RouteView::turned(stop);
    world_from_head.columns[3] = simd_make_float4(head.place, 1.0F);
    for (std::size_t eye = 0; eye < 2; ++eye) {
        const auto world_from_eye = simd_mul(world_from_head, RouteView::head_from_eye(eye));
        auto& view = uniforms.views[eye];
        view.projection_from_world = simd_mul(RouteView::projection(size_, eye), simd_inverse(world_from_eye));
        view.world_from_clip = simd_inverse(view.projection_from_world);
        view.eye_position = world_from_eye.columns[3].xyz;
    }
    return uniforms;
}

std::vector<std::uint8_t> FarView::draw(const client::WorldGround& ground, const Head& head) {
    const auto seen = uniforms(head);
    const client::ViewBounds bounds{seen.views};
    auto world_from_head = matrix_identity_float4x4;
    world_from_head.columns[3] = simd_make_float4(head.place, 1.0F);
    const client::ScenePasses::Scene scene{.people = {},
                                           .ground = ground,
                                           .ground_textures = textures_,
                                           .scene = ground.scene().scene(),
                                           .parts = FrameParts::only(FramePart::Land)
                                                        .with(FramePart::GroundPictures)
                                                        .with(FramePart::Sky)
                                                        .with(FramePart::Water)};
    const client::ScenePasses::Sight sight{.uniforms = seen,
                                           .bounds = bounds,
                                           .world_from_head = world_from_head,
                                           .eye = head.place,
                                           .pixels_high = targets_.points_high(),
                                           .eye_count = 2,
                                           .memory = memory_,
                                           .shown_at = 0.0};
    id<MTLCommandBuffer> commands = [queue_ commandBuffer];
    memory_.begin_frame(commands);
    scene_.prepare(commands, scene, sight);
    id<MTLRenderCommandEncoder> encoder = targets_.begin(commands, seen);
    client::PlateCover nothing;
    scene_.encode(encoder, scene, sight, nothing);
    [encoder endEncoding];
    [commands commit];
    return targets_.read(queue_);
}

std::size_t FarView::corners(const client::WorldGround& ground, const Head& head) {
    const auto seen = uniforms(head);
    const client::ViewBounds bounds{seen.views};
    id<MTLRenderCommandEncoder> encoder = targets_.begin([queue_ commandBuffer], seen);
    far_land_.encode(encoder, {*ground.far_land(), *ground.server_land(), ground.scene(), ground.land_number()},
                     {head.place, bounds}, false);
    [encoder endEncoding];
    std::size_t corners = 0;
    for (const auto& tile : far_land_.shown()) {
        for (const auto cell : tile.cells) {
            corners += cell == 0 ? 0 : client::FarMesh::indices_per_block(cell);
        }
    }
    return corners;
}

}  // namespace vw::frame_times
