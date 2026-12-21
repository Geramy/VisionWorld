#include <VWClient/Render/LoomPresenter.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWClient/Graphics/GraphicsSettings.hpp>
#include <VWClient/Render/GroundTextures.hpp>
#include <VWClient/Render/LoomSceneSync.hpp>
#include <VWPhysics/Backends/Loom/MetalChip.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <format>
#include <vector>

namespace vw::client {
namespace {

/// One-shot startup decode of `ground-detail.ktx` (ASTC 6x6 2D array) into a flat mipmapped RGBA8 buffer.
void upload_ground_detail_atlas(id<MTLDevice> dev, loom_render::LoomWorldRenderer<physics::MetalChip>& renderer) {
    NSURL* folder = NSBundle.mainBundle.resourceURL;
    if (folder == nil) { return; }
    NSURL* ktx = [folder URLByAppendingPathComponent:@"ground-detail.ktx"];
    if (![NSFileManager.defaultManager fileExistsAtPath:ktx.path]) { return; }
    id<MTLTexture> tex = GroundTextures::load(dev, folder, @"ground-detail.ktx");
    id<MTLLibrary> lib = [dev newDefaultLibrary];
    id<MTLFunction> fn = lib != nil ? [lib newFunctionWithName:@"loom_unpack_ground_mip"] : nil;
    if (tex == nil || fn == nil) { return; }
    NSError* err = nil;
    id<MTLComputePipelineState> pso = [dev newComputePipelineStateWithFunction:fn error:&err];
    id<MTLCommandQueue> q = [dev newCommandQueue];
    if (pso == nil || q == nil) { return; }

    const auto base = static_cast<std::uint32_t>(tex.width), slices = std::min<std::uint32_t>(6U, static_cast<std::uint32_t>(tex.arrayLength));
    const auto mips = static_cast<std::uint32_t>(tex.mipmapLevelCount), slice_stride = ((base * base) * 4U - 1U) / 3U;
    const std::size_t total_texels = static_cast<std::size_t>(slices) * slice_stride;
    id<MTLBuffer> staging = [dev newBufferWithLength:total_texels * sizeof(std::uint32_t) options:MTLResourceStorageModeShared];
    if (staging == nil) { return; }

    struct UnpackParams { std::uint32_t slice, side, dst_offset, mip; };
    id<MTLCommandBuffer> cb = [q commandBuffer];
    id<MTLComputeCommandEncoder> enc = [cb computeCommandEncoder];
    [enc setComputePipelineState:pso]; [enc setTexture:tex atIndex:0]; [enc setBuffer:staging offset:0 atIndex:0];
    for (std::uint32_t s = 0; s < slices; ++s) {
        std::uint32_t off = s * slice_stride;
        for (std::uint32_t m = 0; m < mips; ++m) {
            const std::uint32_t side = std::max<std::uint32_t>(1U, base >> m);
            const UnpackParams p{s, side, off, m};
            [enc setBytes:&p length:sizeof(p) atIndex:1];
            [enc dispatchThreads:MTLSizeMake(side, side, 1) threadsPerThreadgroup:MTLSizeMake(std::min(side, 8U), std::min(side, 8U), 1)];
            off += side * side;
        }
    }
    [enc endEncoding]; [cb commit]; [cb waitUntilCompleted];
    const auto* ptr = static_cast<const std::uint32_t*>(staging.contents);
    if (renderer.set_ground_atlas({ptr, total_texels}, static_cast<std::int32_t>(base))) {
        StartupLog::write(std::format("Loom ground-detail atlas decoded ({}x{}, {} slices, {} mips, {:.1f} MB)",
                                      base, base, slices, mips, static_cast<double>(total_texels * 4U) / 1048576.0));
    }
}

}  // namespace

struct LoomPresenter::State {
    State(std::string folder, id<MTLDevice> dev)
        : chip(std::move(folder)), renderer(chip), sync(renderer), blit_done([dev newSharedEvent]) {
        ready = chip.is_ready() && blit_done != nil && renderer.load_kernel("LoomWorldTrace");
        if (ready) {
            sync.init_primitives();
            upload_ground_detail_atlas(dev, renderer);
        }
    }

    physics::MetalChip chip;
    loom_render::LoomWorldRenderer<physics::MetalChip> renderer;
    LoomSceneSync<physics::MetalChip> sync;
    id<MTLSharedEvent> blit_done;
    std::vector<double> gpu_samples;
    std::vector<float> fov_x, fov_y;
    std::array<float, 516> blit_lut{};
    std::array<std::uint64_t, 3> slot_values_{0, 0, 0};
    std::array<std::uint64_t, 3> blit_values_{0, 0, 0};
    std::uint64_t blit_seq = 0;
    std::size_t frame_index = 0;
    std::size_t active_slot = 0;
    bool has_submitted = false, logged_fovea = false, ready = false;
};

LoomPresenter::LoomPresenter(const PipelineFactory& factory, id<MTLDevice> device)
    : device_(device),
      pipeline_(factory.make_pipeline(@"loom_blit_vertex", @"loom_blit_fragment", Blending::Opaque)),
      depth_(factory.make_depth_state(DepthUse::TestAndWrite)) {}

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
            if (state_->gpu_samples.size() >= 60U) {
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
    const bool use_fovea = picture.rates != nil && picture.rates.layerCount > 0U;
    std::uint32_t w = std::min<std::uint32_t>(vw_px, 1920U);
    std::uint32_t h = std::max<std::uint32_t>(1U, (vh_px * w) / std::max<std::uint32_t>(1U, vw_px));
    if (use_fovea) {
        const MTLSize p0 = [picture.rates physicalSizeForLayer:0U];
        const auto pw = static_cast<std::uint32_t>(std::max<NSUInteger>(1U, p0.width));
        const auto ph = static_cast<std::uint32_t>(std::max<NSUInteger>(1U, p0.height));
        w = std::min<std::uint32_t>(pw, 1728U);
        h = std::max<std::uint32_t>(1U, (ph * w) / pw);
        if (!state_->logged_fovea) {
            state_->logged_fovea = true;
            StartupLog::write(std::format("Loom foveated tracing enabled: logical {}x{}, physical {}x{}, tracing {}x{}",
                                          vw_px, vh_px, pw, ph, w, h));
        }
    }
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

    std::int32_t rflags = loom_render::kRenderFlagTileBinning | loom_render::kRenderFlagShadowMap;
    if (GraphicsSettings::loom_compact_bvh()) { rflags |= loom_render::kRenderFlagCompactBvh; }
    if (GraphicsSettings::loom_hardware_rt()) { rflags |= loom_render::kRenderFlagHardwareRt; }
    if (use_fovea) { rflags |= loom_render::kRenderFlagFoveated; state_->fov_x.resize(w); state_->fov_y.resize(h); }

    for (std::size_t i = 0; i < picture.eye_count; ++i) {
        const auto& eye = picture.eyes[i];
        if (use_fovea) {
            const NSUInteger lyr = std::min<NSUInteger>(i, picture.rates.layerCount - 1U);
            const MTLSize ps = [picture.rates physicalSizeForLayer:lyr];
            const float pw = std::max(1.0F, static_cast<float>(ps.width)), ph = std::max(1.0F, static_cast<float>(ps.height));
            const float ox = static_cast<float>(eye.viewport.originX), oy = static_cast<float>(eye.viewport.originY);
            const float vw = std::max(1.0F, static_cast<float>(eye.viewport.width)), vh = std::max(1.0F, static_cast<float>(eye.viewport.height));
            for (std::uint32_t x = 0; x < w; ++x) {
                const float px = ((static_cast<float>(x) + 0.5F) / static_cast<float>(w)) * pw;
                const float sx = [picture.rates mapPhysicalToScreenCoordinates:MTLCoordinate2DMake(px, 0.5F * ph) forLayer:lyr].x;
                state_->fov_x[x] = ((sx - ox) / vw) * 2.0F - 1.0F;
            }
            for (std::uint32_t y = 0; y < h; ++y) {
                const float py = ((static_cast<float>(y) + 0.5F) / static_cast<float>(h)) * ph;
                const float sy = [picture.rates mapPhysicalToScreenCoordinates:MTLCoordinate2DMake(0.5F * pw, py) forLayer:lyr].y;
                state_->fov_y[y] = 1.0F - ((sy - oy) / vh) * 2.0F;
            }
            state_->renderer.set_eye_foveation(i, slot, state_->fov_x, state_->fov_y);
            const std::size_t base = i * 258U;
            for (std::size_t k = 0; k <= 128U; ++k) {
                const float t = static_cast<float>(k) * (1.0F / 128.0F);
                const float px = [picture.rates mapScreenToPhysicalCoordinates:MTLCoordinate2DMake(ox + t * vw, oy + 0.5F * vh) forLayer:lyr].x;
                const float py = [picture.rates mapScreenToPhysicalCoordinates:MTLCoordinate2DMake(ox + 0.5F * vw, oy + t * vh) forLayer:lyr].y;
                state_->blit_lut[base + k] = std::clamp(px / pw, 0.0F, 1.0F);
                state_->blit_lut[base + 129U + k] = std::clamp(py / ph, 0.0F, 1.0F);
            }
        }
        const auto wfe = simd_mul(world_from_head, eye.head_from_eye);
        const float fy = std::max(0.01F, eye.clip_from_eye.columns[1][1]), fx = std::max(0.01F, eye.clip_from_eye.columns[0][0]);
        const simd_float3 fwd = -wfe.columns[2].xyz + wfe.columns[0].xyz * (eye.clip_from_eye.columns[2][0] / fx) +
                                wfe.columns[1].xyz * (eye.clip_from_eye.columns[2][1] / fy);
        loom_render::RenderCamera cam{};
        cam.width = static_cast<std::int32_t>(w); cam.height = static_cast<std::int32_t>(h);
        cam.pos = {wfe.columns[3].x, wfe.columns[3].y, wfe.columns[3].z, 1.0F / fy};
        cam.right = {wfe.columns[0].x, wfe.columns[0].y, wfe.columns[0].z, fy / fx};
        cam.up = {wfe.columns[1].x, wfe.columns[1].y, wfe.columns[1].z, uniforms.sea_level};
        cam.fwd = {fwd.x, fwd.y, fwd.z, 1.0F};
        cam.sun = {sun.x, sun.y, sun.z, uniforms.time_seconds};
        cam.terrain_origin = {state_->sync.terrain_ox(), state_->sync.terrain_oz(),
                              LoomSceneSync<physics::MetalChip>::kTerrainCell, 1.0F / LoomSceneSync<physics::MetalChip>::kTerrainCell};
        cam.sky_horizon = {0.62F, 0.74F, 0.84F, 600.0F}; cam.sky_zenith = {0.10F, 0.27F, 0.58F, 0.0F};
        cam.terrain_bounds = {0.0F, 0.0F, uniforms.clouds.cover, 0.0F}; cam.cloud_seed = uniforms.clouds.seed;
        cam.cloud_pattern = {uniforms.clouds.pattern[0].x, uniforms.clouds.pattern[0].y, uniforms.clouds.pattern[1].x, uniforms.clouds.pattern[1].y};
        cam.cloud_params = {uniforms.clouds.cover, uniforms.clouds.change, 1.0F / loom_render::kCloudPeriodMetres, 0.0F};
        cam.ground_params = {uniforms.ground_offset.x, uniforms.ground_offset.y, uniforms.ground_blur, 0.0F};
        cam.render_flags = rflags;
        state_->renderer.submit_eye(cam, i, slot);
    }
    state_->renderer.send(); state_->has_submitted = true;
    state_->slot_values_[slot] = state_->chip.done_value(); state_->active_slot = slot;
    if (id<MTLSharedEvent> ev = (__bridge id<MTLSharedEvent>)state_->chip.done_event(); ev != nil) {
        [commands encodeWaitForEvent:ev value:state_->slot_values_[slot]];
    }
    active_pixels_ = (__bridge id<MTLBuffer>)state_->chip.native_buffer(state_->renderer.pixels_memory(slot));
    active_w_ = w; active_h_ = h; active_fovea_ = use_fovea;
    return active_pixels_ != nil;
}

void LoomPresenter::encode(id<MTLRenderCommandEncoder> encoder) const {
    if (active_pixels_ == nil || active_w_ == 0U || active_h_ == 0U) { return; }
    const std::array<std::uint32_t, 4> params{active_w_, active_h_, active_w_ * active_h_, active_fovea_ ? 1U : 0U};
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder setFragmentBuffer:active_pixels_ offset:0 atIndex:0];
    [encoder setFragmentBytes:params.data() length:sizeof(params) atIndex:1];
    if (active_fovea_ && state_) {
        [encoder setFragmentBytes:state_->blit_lut.data() length:state_->blit_lut.size() * sizeof(float) atIndex:2];
    }
    [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
}

void LoomPresenter::after_encode(id<MTLCommandBuffer> commands) {
    if (!state_ || state_->blit_done == nil) { return; }
    const std::uint64_t seq = ++state_->blit_seq;
    state_->blit_values_[state_->active_slot] = seq;
    [commands encodeSignalEvent:state_->blit_done value:seq];
}

}  // namespace vw::client
