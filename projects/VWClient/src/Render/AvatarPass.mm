#include <VWClient/Render/AvatarPass.hpp>

#include <VWClient/Render/SceneUniformRing.hpp>
#include <VWClient/Terrain/PreviewTerrain.hpp>

#include <algorithm>
#include <limits>

namespace vw::client {
namespace {

constexpr std::size_t kBytesPerFrame = sizeof(VWAvatar) * AvatarPass::kMaxAvatars;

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
      shadow_depth_(factory.make_depth_state(DepthUse::TestOnly)),
      avatars_([device newBufferWithLength:kBytesPerFrame * SceneUniformRing::kFramesInFlight
                                   options:MTLResourceStorageModeShared]),
      levels_{FigureLevel{device, 0.02F, 8.0F}, FigureLevel{device, 0.04F, 30.0F},
              FigureLevel{device, 0.06F, std::numeric_limits<float>::infinity()}} {}

void AvatarPass::encode(id<MTLRenderCommandEncoder> encoder, std::span<const AvatarPose> poses,
                        simd_float3 eye, std::size_t slot) {
    if (poses.empty()) {
        return;
    }
    place(poses, eye);
    const auto offset = slot * kBytesPerFrame;
    auto* const bytes = static_cast<std::byte*>(avatars_.contents) + offset;
    std::ranges::transform(placed_, reinterpret_cast<VWAvatar*>(bytes), &Placed::avatar);
    [encoder setVertexBuffer:avatars_ offset:offset atIndex:VWBufferIndexAvatars];
    draw_shadows(encoder);
    draw_figures(encoder);
}

void AvatarPass::place(std::span<const AvatarPose> poses, simd_float3 eye) {
    placed_.clear();
    for (const auto& pose : poses) {
        const auto avatar = place_on_land(pose);
        placed_.push_back({avatar, simd_distance(avatar.position, eye) / avatar.scale});
    }
    std::ranges::sort(placed_, {}, &Placed::metres);
    placed_.resize(std::min(placed_.size(), kMaxAvatars));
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

void AvatarPass::draw_shadows(id<MTLRenderCommandEncoder> encoder) const {
    [encoder setRenderPipelineState:shadow_pipeline_];
    [encoder setDepthStencilState:shadow_depth_];
    // Towards the eye, so the ground it lies on does not hide it.
    [encoder setDepthBias:16 slopeScale:2 clamp:0];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangle
                vertexStart:0
                vertexCount:6
              instanceCount:placed_.size()];
    [encoder setDepthBias:0 slopeScale:0 clamp:0];
}

void AvatarPass::draw_figures(id<MTLRenderCommandEncoder> encoder) const {
    [encoder setRenderPipelineState:figure_pipeline_];
    [encoder setDepthStencilState:figure_depth_];
    auto first = placed_.begin();
    for (const auto& level : levels_) {
        const auto last =
            std::ranges::upper_bound(first, placed_.end(), level.up_to_metres, {}, &Placed::metres);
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

}  // namespace vw::client
