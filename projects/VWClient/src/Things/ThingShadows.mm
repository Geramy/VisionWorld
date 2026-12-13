#include <VWClient/Things/ThingShadows.hpp>

#include <VWClient/Render/ShaderTypes.h>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

/// Shadows lie flat, so from the eyes of a person they soon become a line. They fade out
/// before that, from about 8 pixels of a headset to 4.
float strength_of(const VWThing& thing, float reach, simd_float3 eye) {
    constexpr float kFurthest = 90.0F;
    constexpr float kSmallest = 0.002F;
    const auto metres = std::max(simd_distance(thing.place, eye), 1.0F);
    const auto above = std::max(std::abs(eye.y - thing.place.y + reach), 0.5F);
    const auto seen = 2.0F * reach * above / (metres * metres);
    return std::clamp(std::min(seen / kSmallest - 1.0F, 4.0F * (1.0F - metres / kFurthest)), 0.0F, 1.0F);
}

}  // namespace

ThingShadows::ThingShadows(const PipelineFactory& factory, id<MTLDevice> device)
    : device_(device),
      pipeline_(factory.make_pipeline(@"thing_shadow_vertex", @"thing_shadow_fragment",
                                      Blending::Transparent)),
      depth_(factory.make_depth_state(DepthUse::TestOnly)) {}

void ThingShadows::prepare(const PlacedThings& placed, const WorldGround& ground, const Sight& sight,
                           std::size_t slot) {
    constexpr float kLowestSun = 0.05F;
    slot_ = slot;
    shadows_.clear();
    if (sight.sun.y < kLowestSun) {
        return;
    }
    thrown_.follow(ground, sight.sun);
    for (std::size_t number = 0; number < ThingMeshes::kCount; ++number) {
        for (const auto& thing : placed.with_mesh(number)) {
            add(thing, ThingMeshes::shape_of(number), ground, sight);
        }
    }
    if (shadows_.empty()) {
        return;
    }
    auto& buffer = buffers_[slot_];
    if (buffer.length < shadows_.size() * sizeof(VWThingShadow)) {
        constexpr std::size_t kFewest = 128;
        buffer = [device_ newBufferWithLength:std::max(kFewest, shadows_.size() * 2) * sizeof(VWThingShadow)
                                      options:MTLResourceStorageModeShared];
    }
    std::ranges::copy(shadows_, static_cast<VWThingShadow*>(buffer.contents));
}

void ThingShadows::add(const VWThing& thing, things::Shape shape, const WorldGround& ground,
                       const Sight& sight) {
    constexpr float kMostReach = 12.0F;
    const auto reach = simd_length(thing.size) / 2;
    const auto strength = strength_of(thing, reach, sight.eye);
    if (reach > kMostReach || strength <= 0.0F) {
        return;
    }
    const auto* thrown = thrown_.find(thing, shape, ground);
    if (thrown == nullptr) {
        return;
    }
    const simd_float3 size{reach / sight.sun.y, reach, reach / sight.sun.y};
    if (sight.bounds.may_see(thrown->ground - size, thrown->ground + size)) {
        shadows_.push_back(*thrown);
        shadows_.back().strength = strength;
    }
}

void ThingShadows::encode(id<MTLRenderCommandEncoder> encoder) const {
    if (shadows_.empty()) {
        return;
    }
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder setVertexBuffer:buffers_[slot_] offset:0 atIndex:VWBufferIndexThings];
    [encoder setFragmentBuffer:buffers_[slot_] offset:0 atIndex:VWBufferIndexThings];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip
                vertexStart:0
                vertexCount:4
              instanceCount:shadows_.size()];
}

}  // namespace vw::client
