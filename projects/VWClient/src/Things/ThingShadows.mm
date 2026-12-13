#include <VWClient/Things/ThingShadows.hpp>

#include <VWClient/Render/ShaderTypes.h>

#include <algorithm>
#include <bit>
#include <cmath>
#include <span>
#include <utility>

namespace vw::client {
namespace {

/// Shadows lie flat, so from the eyes of a person they soon become a line. They fade out
/// before that, from about 8 pixels of a headset to 4.
constexpr float kFurthest = 90.0F;

float strength_of(simd_float3 place, float reach, simd_float3 eye) {
    constexpr float kSmallest = 0.002F;
    const auto metres = std::max(simd_distance(place, eye), 1.0F);
    const auto above = std::max(std::abs(eye.y - place.y + reach), 0.5F);
    const auto seen = 2.0F * reach * above / (metres * metres);
    return std::clamp(std::min(seen / kSmallest - 1.0F, 4.0F * (1.0F - metres / kFurthest)), 0.0F, 1.0F);
}

}  // namespace

ThingShadows::ThingShadows(const PipelineFactory& factory)
    : pipeline_(factory.make_pipeline(@"thing_shadow_vertex", @"thing_shadow_fragment",
                                      Blending::Transparent)),
      depth_(factory.make_depth_state(DepthUse::TestOnly)) {}

void ThingShadows::prepare(const SceneList& list, const ThingScene& things, const WorldGround& ground,
                           const Sight& sight, FrameMemory& memory) {
    constexpr float kLowestSun = 0.05F;
    shadows_.clear();
    if (!sight.is_wanted || sight.sun.y < kLowestSun) {
        return;
    }
    thrown_.follow(ground, sight.sun, list.room());
    const auto beyond = [&](std::size_t block, std::uint32_t filled) { return thrown_.beyond(block, filled); };
    list.each_near(kFurthest, beyond, [&](const NearThing& thing) {
        add(thing, things, ground, sight);
    });
    if (shadows_.empty()) {
        return;
    }
    drawn_ = memory.write(std::span{std::as_const(shadows_)});
}

void ThingShadows::add(const NearThing& thing, const ThingScene& things, const WorldGround& ground,
                       const Sight& sight) {
    constexpr float kMostReach = 12.0F;
    const auto& [x, y, z] = thing.instance.place;
    const auto& size = thing.instance.size;
    const simd_float3 place{x, y, z};
    const auto reach = std::hypot(size.x, size.y, size.z) / 2;
    const auto strength = strength_of(place, reach, sight.eye);
    if (reach > kMostReach || strength <= 0.0F) {
        return;
    }
    const auto* thrown = thrown_.find(thing, ground);
    if (thrown == nullptr) {
        return;
    }
    const simd_float3 wide{reach / sight.sun.y, reach, reach / sight.sun.y};
    const auto middle = place + thrown->from_thing;
    thrown_.note(thing, simd_length(thrown->from_thing) + simd_length(wide));
    if (sight.bounds.may_see(middle - wide, middle + wide)) {
        // The outline of what was imported is not known here, and a round one is wrong least.
        const auto* facts = things.shape_of(thing.model);
        const auto shape = facts != nullptr ? facts->shape : things::Shape::Ball;
        shadows_.push_back({.thing = std::bit_cast<VWThing>(thing.instance),
                            .ground = middle,
                            .ground_normal = thrown->ground_normal,
                            .along = thrown->along,
                            .across = thrown->across,
                            .strength = strength,
                            .shape = static_cast<unsigned int>(shape)});
    }
}

void ThingShadows::encode(id<MTLRenderCommandEncoder> encoder) const {
    if (shadows_.empty()) {
        return;
    }
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    drawn_.bind(encoder, VWBufferIndexThings);
    [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip
                vertexStart:0
                vertexCount:4
              instanceCount:shadows_.size()];
}

}  // namespace vw::client
