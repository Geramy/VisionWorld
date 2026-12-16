#include <VWClient/Render/LoomPresenter.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWClient/Graphics/GraphicsSettings.hpp>
#include <VWClient/Render/LoomSceneSync.hpp>
#include <VWPhysics/Backends/Loom/MetalChip.hpp>

#include <algorithm>
#include <format>
#include <vector>

namespace vw::client {

struct LoomPresenter::State {
    explicit State(std::string folder) : chip(std::move(folder)), renderer(chip), sync(renderer) {
        ready = chip.is_ready() && renderer.load_kernel("LoomWorldTrace");
        if (ready) { sync.init_primitives(); }
    }

    physics::MetalChip chip;
    loom_render::LoomWorldRenderer<physics::MetalChip> renderer;
    LoomSceneSync<physics::MetalChip> sync;
    std::vector<double> gpu_samples;
    bool ready = false;
};

LoomPresenter::LoomPresenter(const PipelineFactory& factory, id<MTLDevice> device)
    : device_(device),
      pipeline_(factory.make_pipeline(@"loom_blit_vertex", @"loom_blit_fragment", Blending::Opaque)),
      depth_(factory.make_depth_state(DepthUse::TestOnly)) {}

LoomPresenter::~LoomPresenter() = default;

bool LoomPresenter::render(const EyePicture& picture, const simd_float4x4& world_from_head,
                           const WorldMoment& moment, const VWSceneUniforms& uniforms) {
    if (!state_) {
        const auto folder = GraphicsSettings::loom_kernel_folder();
        if (folder.empty()) { return false; }
        state_ = std::make_unique<State>(folder);
    }
    if (!state_->ready || picture.eye_count == 0) { return false; }

    const auto vw_px = static_cast<NSUInteger>(std::max(1.0, picture.eyes[0].viewport.width));
    const auto vh_px = static_cast<NSUInteger>(std::max(1.0, picture.eyes[0].viewport.height));
    const NSUInteger w = std::min<NSUInteger>(vw_px, 1920U);
    const NSUInteger h = std::max<NSUInteger>(1U, (vh_px * w) / std::max<NSUInteger>(vw_px, 1U));
    if (frames_ == nil || tex_w_ != w || tex_h_ != h || frames_.arrayLength != picture.eye_count) {
        MTLTextureDescriptor* desc = [MTLTextureDescriptor
            texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm_sRGB width:w height:h mipmapped:NO];
        desc.textureType = MTLTextureType2DArray;
        desc.arrayLength = picture.eye_count;
        desc.usage = MTLTextureUsageShaderRead;
        frames_ = [device_ newTextureWithDescriptor:desc];
        tex_w_ = w;
        tex_h_ = h;
    }

    const auto head_pos = world_from_head.columns[3].xyz;
    const auto head_fwd = -world_from_head.columns[2].xyz;
    state_->sync.sync_terrain(moment.ground, head_pos.x, head_pos.z);
    state_->sync.sync_instances(moment, head_pos.x, head_pos.y, head_pos.z, head_fwd.x, head_fwd.z);

    const simd_float3 sun = simd_normalize(uniforms.sun_direction);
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

        double gpu_ms = 0.0;
        if (!state_->renderer.render(cam, gpu_ms)) { return false; }
        state_->gpu_samples.push_back(gpu_ms);
        if (state_->gpu_samples.size() >= 240U) {
            auto& s = state_->gpu_samples;
            std::ranges::sort(s);
            StartupLog::write(std::format(
                "LoomWorldTrace GPU ({}x{}, {} inst, {} tris): half {:.2f} ms, 95% {:.2f} ms, worst {:.2f} ms",
                w, h, state_->sync.instance_count(), state_->renderer.triangle_count(),
                s[s.size() / 2U], s[(s.size() * 95U) / 100U], s.back()));
            s.clear();
        }
        [frames_ replaceRegion:MTLRegionMake2D(0, 0, w, h) mipmapLevel:0 slice:i
                     withBytes:state_->renderer.pixels() bytesPerRow:w * 4U bytesPerImage:w * h * 4U];
    }
    return true;
}

void LoomPresenter::encode(id<MTLRenderCommandEncoder> encoder) const {
    if (frames_ == nil) { return; }
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder setFragmentTexture:frames_ atIndex:0];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
}

}  // namespace vw::client
