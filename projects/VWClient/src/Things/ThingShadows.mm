#include <VWClient/Things/ThingShadows.hpp>

#include <VWClient/Render/ShaderTypes.h>

#include <algorithm>

namespace vw::client {
ThingShadows::ThingShadows(const PipelineFactory& factory)
    : pipeline_(factory.make_pipeline(@"thing_shadow_vertex", @"thing_shadow_fragment",
                                      Blending::Transparent)),
      depth_(factory.make_depth_state(DepthUse::OnGround)) {}

void ThingShadows::prepare(SceneList& list, const ThingScene& things, const WorldGround& ground,
                           const Sight& sight, FrameMemory& memory) {
    constexpr float kLowestSun = 0.05F;
    count_ = 0;
    near_.clear();
    if (!sight.is_wanted || sight.sun.y < kLowestSun) {
        return;
    }
    thrown_.follow(ground, sight.sun, list.block_count());
    near_.reserve(list.block_count());
    // Who runs needs more than a second for this way, and in it a whole street can be prepared.
    constexpr float kSoonNear = 10.0F;
    list.each_block_near(VW_FURTHEST_SHADOW + kSoonNear, [&](std::size_t number, const ThingBlock& block, const CellSight& from) {
        if (!block.is_near(from, VW_FURTHEST_SHADOW)) {
            thrown_.prepare(number, block, things, ground);
            return;
        }
        const auto thrown = thrown_.of(number, block, things, ground);
        if (!thrown.shadows.empty() && block.may_see_around(from, thrown.beyond)) {
            near_.push_back(thrown.shadows);
            count_ += thrown.shadows.size();
        }
    });
    if (count_ == 0) {
        return;
    }
    const auto drawn = memory.take<VWThingShadow>(count_);
    drawn_ = drawn.place;
    auto out = drawn.values.begin();
    for (const auto shadows : near_) {
        out = std::ranges::copy(shadows, out).out;
    }
}

void ThingShadows::encode(id<MTLRenderCommandEncoder> encoder) const {
    if (count_ == 0) {
        return;
    }
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    drawn_.bind(encoder, VWBufferIndexThings);
    [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip
                vertexStart:0
                vertexCount:4
              instanceCount:count_];
}

}  // namespace vw::client
