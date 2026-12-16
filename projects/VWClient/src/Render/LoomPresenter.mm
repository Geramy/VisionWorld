#include <VWClient/Render/LoomPresenter.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWClient/Graphics/GraphicsSettings.hpp>
#include <VWClient/Render/LoomSceneSync.hpp>
#include <VWPhysics/Backends/Loom/MetalChip.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <format>
#include <vector>

namespace vw::client {

struct LoomPresenter::State {
    State(std::string folder, id<MTLDevice> dev)
        : chip(std::move(folder)), renderer(chip), sync(renderer), blit_done([dev newSharedEvent]) {
        ready = chip.is_ready() && blit_done != nil && renderer.load_kernel("LoomWorldTrace");
        if (ready) { sync.init_primitives(); }
    }

    physics::MetalChip chip;
    loom_render::LoomWorldRenderer<physics::MetalChip> renderer;
    LoomSceneSync<physics::MetalChip> sync;
    id<MTLSharedEvent> blit_done;
    std::vector<double> gpu_samples;
    std::array<std::uint64_t, 3> slot_values_{0, 0, 0};
    std::array<std::uint64_t, 3> blit_values_{0, 0, 0};
    std::uint64_t blit_seq = 0;
    std::size_t frame_index = 0;
    std::size_t active_slot = 0;
    bool has_submitted = false;
    bool ready = false;
};

LoomPresenter::LoomPresenter(const PipelineFactory& factory, id<MTLDevice> device)
    : device_(device),
      pipeline_(factory.make_pipeline(@"loom_blit_vertex", @"loom_blit_fragment", Blending::Opaque)),
      depth_(factory.make_depth_state(DepthUse::TestOnly)) {}

LoomPresenter::~LoomPresenter() = default;

bool LoomPresenter::render(id<MTLCommandBuffer> commands, const EyePicture& picture,
                           const simd_float4x4& world_from_head,
                           const WorldMoment& moment, const VWSceneUniforms& uniforms) {
    if (!state_) {
        const auto folder = GraphicsSettings::loom_kernel_folder();
        if (folder.empty()) { return false; }
        state_ = std::make_unique<State>(folder, device_);
    }
    if (!state_->ready || picture.eye_count == 0) { return false; }

    // Record completed GPU timing of the previous frame without stalling the CPU thread!
    if (state_->has_submitted && state_->chip.is_idle()) {
        const double prev_ms = state_->chip.milliseconds();
        if (prev_ms > 0.0) {
            state_->gpu_samples.push_back(prev_ms);
            if (state_->gpu_samples.size() >= 240U) {
                auto& s = state_->gpu_samples;
                std::ranges::sort(s);
                StartupLog::write(std::format(
                    "LoomWorldTrace GPU ({}x{}, {} inst, {} sh-nodes, {} tris): half {:.2f} ms, 95% {:.2f} ms, worst {:.2f} ms",
                    active_w_, active_h_, state_->sync.instance_count(),
                    state_->renderer.shadow_tlas_node_count(), state_->renderer.triangle_count(),
                    s[s.size() / 2U], s[(s.size() * 95U) / 100U], s.back()));
                s.clear();
            }
        }
    }

    const auto vw_px = static_cast<std::uint32_t>(std::max(1.0, picture.eyes[0].viewport.width));
    const auto vh_px = static_cast<std::uint32_t>(std::max(1.0, picture.eyes[0].viewport.height));
    const std::uint32_t w = std::min<std::uint32_t>(vw_px, 1920U);
    const std::uint32_t h = std::max<std::uint32_t>(1U, (vh_px * w) / std::max<std::uint32_t>(1U, vw_px));
    const std::size_t slot = state_->frame_index++ % loom_render::LoomWorldRenderer<physics::MetalChip>::kFrameSlots;
    // Wait for BOTH Loom compute AND the previous Metal display blit to finish with this slot!
    if (!state_->chip.wait_value(state_->slot_values_[slot])) { return false; }
    const std::uint64_t bv = state_->blit_values_[slot];
    if (bv > 0U && state_->blit_done.signaledValue < bv) {
        if (![state_->blit_done waitUntilSignaledValue:bv timeoutMS:50]) { return false; }
    }

    const auto head_pos = world_from_head.columns[3].xyz;
    const auto head_fwd = -world_from_head.columns[2].xyz;
    const simd_float3 sun = simd_normalize(uniforms.sun_direction);
    state_->sync.sync_terrain(moment.ground, head_pos.x, head_pos.z);
    state_->sync.sync_instances(moment, head_pos.x, head_pos.y, head_pos.z, head_fwd.x, head_fwd.z,
                                {sun.x, sun.y, sun.z});

    if (!state_->renderer.prepare_frame(static_cast<std::int32_t>(w), static_cast<std::int32_t>(h),
                                        picture.eye_count, slot)) {
        return false;
    }

    std::int32_t rflags = loom_render::kRenderFlagTileBinning;
    if (GraphicsSettings::loom_compact_bvh()) { rflags |= loom_render::kRenderFlagCompactBvh; }

    for (std::size_t i = 0; i < picture.eye_count; ++i) {
        const auto& eye = picture.eyes[i];
        const auto wfe = simd_mul(world_from_head, eye.head_from_eye);
        const float fy = std::max(0.01F, eye.clip_from_eye.columns[1][1]);
        const float fx = std::max(0.01F, eye.clip_from_eye.columns[0][0]);
        loom_render::RenderCamera cam{};
        cam.width = static_cast<std::int32_t>(w);
        cam.height = static_cast<std::int32_t>(h);
        cam.pos = {wfe.columns[3].x, wfe.columns[3].y, wfe.columns[3].z, 1.0F / fy};
        cam.right = {wfe.columns[0].x, wfe.columns[0].y, wfe.columns[0].z, fy / fx};
        cam.up = {wfe.columns[1].x, wfe.columns[1].y, wfe.columns[1].z, uniforms.sea_level};
        cam.fwd = {-wfe.columns[2].x, -wfe.columns[2].y, -wfe.columns[2].z, 1.0F};
        cam.sun = {sun.x, sun.y, sun.z, uniforms.time_seconds};
        cam.terrain_origin = {state_->sync.terrain_ox(), state_->sync.terrain_oz(),
                              LoomSceneSync<physics::MetalChip>::kTerrainCell,
                              1.0F / LoomSceneSync<physics::MetalChip>::kTerrainCell};
        cam.sky_horizon = {0.66F, 0.80F, 0.96F, 280.0F};
        cam.sky_zenith = {0.10F, 0.34F, 0.78F, 0.0F};
        cam.terrain_bounds = {0.0F, 0.0F, 0.62F, 0.0F};
        cam.render_flags = rflags;
        state_->renderer.submit_eye(cam, i, slot);
    }
    state_->renderer.send();
    state_->has_submitted = true;
    state_->slot_values_[slot] = state_->chip.done_value();
    state_->active_slot = slot;

    // Zero-copy GPU-to-GPU handoff: Metal render pass waits on Loom's MTLSharedEvent directly!
    id<MTLSharedEvent> ev = (__bridge id<MTLSharedEvent>)state_->chip.done_event();
    if (ev != nil) {
        [commands encodeWaitForEvent:ev value:state_->slot_values_[slot]];
    }
    active_pixels_ = (__bridge id<MTLBuffer>)state_->chip.native_buffer(state_->renderer.pixels_memory(slot));
    active_w_ = w;
    active_h_ = h;
    return active_pixels_ != nil;
}

void LoomPresenter::encode(id<MTLRenderCommandEncoder> encoder) const {
    if (active_pixels_ == nil || active_w_ == 0U || active_h_ == 0U) { return; }
    const std::array<std::uint32_t, 4> params{active_w_, active_h_, active_w_ * active_h_, 0U};
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder setFragmentBuffer:active_pixels_ offset:0 atIndex:0];
    [encoder setFragmentBytes:params.data() length:sizeof(params) atIndex:1];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
}

void LoomPresenter::after_encode(id<MTLCommandBuffer> commands) {
    if (!state_ || state_->blit_done == nil) { return; }
    const std::uint64_t seq = ++state_->blit_seq;
    state_->blit_values_[state_->active_slot] = seq;
    [commands encodeSignalEvent:state_->blit_done value:seq];
}

}  // namespace vw::client
