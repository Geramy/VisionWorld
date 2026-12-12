#include <VWClient/Render/AvatarPass.hpp>

#include <VWClient/Avatar/FigureMesh.hpp>
#include <VWClient/Render/Upload.hpp>
#include <VWClient/Terrain/PreviewTerrain.hpp>
#include <VWShared/Packets/Movement/VWAvatarsPacket.hpp>

#include <algorithm>
#include <array>

namespace vw::client {
namespace {

/// The server never shows more players than this at once.
constexpr std::size_t kMaxAvatars = packets::VWAvatarsPacket::kMaxAvatars;

/// Metal copies this much with the commands, so no buffer is needed.
constexpr std::size_t kMaxInlineBytes = 4096;
static_assert(sizeof(VWAvatar) * kMaxAvatars <= kMaxInlineBytes);

/// Waders stay this deep, with their heads above the sea.
constexpr float kMaxWaterDepthMetres = 1.0F;

/// Mixes the bits, because neighbours often have consecutive ids.
std::uint32_t look_of(PlayerId player) {
    return static_cast<std::uint32_t>(
        (static_cast<std::uint64_t>(player) * 0x9E37'79B9'7F4A'7C15ULL) >> 32);
}

}  // namespace

AvatarPass::AvatarPass(const PipelineFactory& factory, id<MTLDevice> device)
    : figure_pipeline_(
          factory.make_pipeline(@"avatar_vertex", @"avatar_fragment", Blending::Opaque)),
      shadow_pipeline_(factory.make_pipeline(@"avatar_shadow_vertex", @"avatar_shadow_fragment",
                                             Blending::Transparent)),
      figure_depth_(factory.make_depth_state(DepthUse::TestAndWrite)),
      shadow_depth_(factory.make_depth_state(DepthUse::TestOnly)) {
    const FigureMesh mesh;
    vertices_ = upload(device, mesh.vertices());
    indices_ = upload(device, mesh.indices());
    index_count_ = mesh.indices().size();
}

void AvatarPass::encode(id<MTLRenderCommandEncoder> encoder,
                        std::span<const AvatarPose> poses) const {
    if (poses.empty()) {
        return;
    }
    std::array<VWAvatar, kMaxAvatars> avatars;
    const auto count = std::min(poses.size(), kMaxAvatars);
    std::ranges::transform(poses.first(count), avatars.begin(), place_on_land);
    [encoder setVertexBytes:avatars.data()
                     length:count * sizeof(VWAvatar)
                    atIndex:VWBufferIndexAvatars];
    draw_shadows(encoder, count);
    draw_figures(encoder, count);
}

/// The server knows no land yet, so a player's height counts from the ground.
VWAvatar AvatarPass::place_on_land(const AvatarPose& pose) {
    auto ground = PreviewTerrain::surface_at(pose.offset.x(), pose.offset.z());
    ground.position.y = std::max(ground.position.y,
                                 PreviewTerrain::kSeaLevel - kMaxWaterDepthMetres * pose.scale) +
                        pose.offset.y();
    return {.position = ground.position,
            .ground_normal = ground.normal,
            .yaw = pose.yaw,
            .scale = pose.scale,
            .stride = pose.stride,
            .speed = pose.metres_per_second,
            .look = look_of(pose.player)};
}

void AvatarPass::draw_shadows(id<MTLRenderCommandEncoder> encoder, NSUInteger count) const {
    [encoder setRenderPipelineState:shadow_pipeline_];
    [encoder setDepthStencilState:shadow_depth_];
    // Towards the eye, so the ground it lies on does not hide it.
    [encoder setDepthBias:16 slopeScale:2 clamp:0];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangle
                vertexStart:0
                vertexCount:6
              instanceCount:count];
    [encoder setDepthBias:0 slopeScale:0 clamp:0];
}

void AvatarPass::draw_figures(id<MTLRenderCommandEncoder> encoder, NSUInteger count) const {
    [encoder setRenderPipelineState:figure_pipeline_];
    [encoder setDepthStencilState:figure_depth_];
    [encoder setVertexBuffer:vertices_ offset:0 atIndex:VWBufferIndexVertices];
    [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                        indexCount:index_count_
                         indexType:MTLIndexTypeUInt32
                       indexBuffer:indices_
                 indexBufferOffset:0
                     instanceCount:count];
}

}  // namespace vw::client
