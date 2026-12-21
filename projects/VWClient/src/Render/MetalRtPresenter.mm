#include <VWClient/Render/MetalRtPresenter.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWClient/Render/LoomSceneSync.hpp>
#include <VWLoomRender/Backend/LoomPassProfiler.hpp>
#include <VWPhysics/Backends/Loom/IChip.hpp>
#include <VWPhysics/Backends/Loom/MetalRtAccel.hpp>
#include <VWPhysics/Stages/IBackEnd.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace vw::client {
namespace {

/// Minimal CPU-only `IChip` adapter so `MetalRtPresenter` reuses `LoomSceneSync` + `LoomScenePool`.
struct PoolOnlyChip : physics::IChip<PoolOnlyChip> {
    static constexpr physics::BackEndId kId = physics::BackEndId::Processor;
    [[nodiscard]] bool do_is_ready() const { return false; }
    [[nodiscard]] physics::ChipMemory do_take(std::size_t, physics::MemoryUse) { return {}; }
    void do_give_back(const physics::ChipMemory&) {}
    [[nodiscard]] physics::KernelId do_load(std::string_view) { return physics::KernelId::None; }
    void do_launch(physics::KernelId, std::span<const physics::ChipMemory>, const physics::Workgroups&, physics::Order) {}
    void do_send() {}
    [[nodiscard]] bool do_finish() { return true; }
    [[nodiscard]] bool do_is_idle() { return true; }
    [[nodiscard]] double do_milliseconds() { return 0.0; }
};

template <typename T>
id<MTLBuffer> make_buffer(id<MTLDevice> dev, std::span<const T> items) {
    if (items.empty()) {
        std::array<std::uint8_t, 64> zeros{};
        return [dev newBufferWithBytes:zeros.data() length:zeros.size() options:MTLResourceStorageModeShared];
    }
    id<MTLBuffer> buf = [dev newBufferWithLength:std::max<std::size_t>(64U, items.size_bytes()) options:MTLResourceStorageModeShared];
    if (buf != nil) { std::memcpy(buf.contents, items.data(), items.size_bytes()); }
    return buf;
}

id<MTLTexture> make_cloud_map(id<MTLDevice> dev) {
    const auto s = static_cast<NSUInteger>(loom_render::kCloudMapSize);
    MTLTextureDescriptor* desc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                                                                    width:s height:s mipmapped:NO];
    desc.storageMode = MTLStorageModePrivate;
    desc.usage = MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite;
    return [dev newTextureWithDescriptor:desc];
}

}  // namespace

struct MetalRtPresenter::State {
    static constexpr std::size_t kFrameSlots = 3U;

    explicit State(id<MTLDevice> dev)
        : renderer(chip),
          sync(renderer),
          build_queue([dev newCommandQueue]),
          accel((__bridge void*)dev, (__bridge void*)build_queue, nil),
          cloud_map(make_cloud_map(dev)) {
        if (!accel.is_supported() || build_queue == nil || cloud_map == nil) { return; }
        id<MTLLibrary> lib = [dev newDefaultLibrary];
        id<MTLFunction> f_world = lib != nil ? [lib newFunctionWithName:@"metal_rt_world"] : nil;
        id<MTLFunction> f_cloud = lib != nil ? [lib newFunctionWithName:@"metal_rt_bake_clouds"] : nil;
        if (f_world == nil || f_cloud == nil) { return; }
        NSError* err = nil;
        world_pso = [dev newComputePipelineStateWithFunction:f_world error:&err];
        cloud_pso = [dev newComputePipelineStateWithFunction:f_cloud error:&err];
        if (world_pso == nil || cloud_pso == nil) { return; }
        sync.init_primitives();
        ready = true;
        StartupLog::write("MetalRtPresenter initialized (native Metal HW-RT full-parity world shader)");
    }

    bool sync_gpu(id<MTLDevice> dev, std::uint64_t land_num) {
        const auto& pool = loom_render::LoomPassProfiler::pool_of(renderer);
        bool dirty = false;
        if (pool.blas_slices.size() != synced_blas || pool.tris.size() != synced_tris ||
            pool.model_atlas.size() != synced_atlas || tris_buf == nil) {
            if (!accel.sync_blas(pool.tris, pool.blas_slices, dirty)) { return false; }
            tris_buf = make_buffer(dev, std::span<const physics::MeshTriangle>{pool.tris});
            colors_buf = make_buffer(dev, std::span<const loom_render::TriColor>{pool.colors});
            tri_uvs_buf = make_buffer(dev, std::span<const loom_render::TriUv>{pool.tri_uvs});
            model_atlas_buf = make_buffer(dev, std::span<const std::uint32_t>{pool.model_atlas});
            synced_blas = pool.blas_slices.size();
            synced_tris = pool.tris.size();
            synced_atlas = pool.model_atlas.size();
            tlas_dirty = true;
        }
        const bool inst_changed = tlas_dirty || !accel.has_tlas() ||
            pool.rt_instances.size() != cached_rt_insts.size() ||
            (!pool.rt_instances.empty() &&
             std::memcmp(pool.rt_instances.data(), cached_rt_insts.data(),
                         pool.rt_instances.size() * sizeof(physics::RtInstanceDesc)) != 0);
        if (inst_changed) {
            if (pool.rt_instances.empty()) {
                const physics::RtInstanceDesc dummy{{1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}, 0U, 0U};
                if (!accel.sync_tlas(std::span{&dummy, 1U}, dirty).data) { return false; }
            } else if (!accel.sync_tlas(pool.rt_instances, dirty).data) {
                return false;
            }
            cached_rt_insts = pool.rt_instances;
            inst_buf = make_buffer(dev, std::span<const loom_render::LoomInstance>{pool.instances});
            tlas_dirty = false;
        }
        if (terrain_buf == nil || land_num != synced_land || sync.terrain_ox() != synced_tox ||
            sync.terrain_oz() != synced_toz || pool.terrain.size() != synced_terr_sz) {
            terrain_buf = make_buffer(dev, std::span<const float>{pool.terrain});
            synced_land = land_num;
            synced_tox = sync.terrain_ox();
            synced_toz = sync.terrain_oz();
            synced_terr_sz = pool.terrain.size();
        }
        return tris_buf != nil && colors_buf != nil && tri_uvs_buf != nil &&
               model_atlas_buf != nil && inst_buf != nil && terrain_buf != nil && accel.has_tlas();
    }

    PoolOnlyChip chip;
    loom_render::LoomWorldRenderer<PoolOnlyChip> renderer;
    LoomSceneSync<PoolOnlyChip> sync;
    id<MTLCommandQueue> build_queue;
    physics::MetalRtAccel accel;
    id<MTLTexture> cloud_map;
    id<MTLComputePipelineState> world_pso = nil, cloud_pso = nil;
    id<MTLBuffer> tris_buf = nil, colors_buf = nil, tri_uvs_buf = nil, model_atlas_buf = nil, inst_buf = nil, terrain_buf = nil;
    std::array<id<MTLBuffer>, kFrameSlots> pixel_bufs_{nil, nil, nil};
    std::vector<physics::RtInstanceDesc> cached_rt_insts;
    std::array<float, 3> cl_sun{};
    std::uint32_t cl_seed = 0;
    float cl_cover = -1.0F, cl_change = -1.0F, synced_tox = 1.0e30F, synced_toz = 1.0e30F;
    std::uint64_t synced_land = ~0ULL;
    std::size_t synced_blas = 0, synced_tris = 0, synced_atlas = 0, synced_terr_sz = 0, frame_idx = 0;
    bool ready = false, tlas_dirty = true, cloud_dirty = true;
};

MetalRtPresenter::MetalRtPresenter(const PipelineFactory& factory, id<MTLDevice> device)
    : device_(device),
      pipeline_(factory.make_pipeline(@"loom_blit_vertex", @"loom_blit_fragment", Blending::Opaque)),
      depth_(factory.make_depth_state(DepthUse::TestAndWrite)) {}

MetalRtPresenter::~MetalRtPresenter() = default;

bool MetalRtPresenter::render(id<MTLCommandBuffer> commands, const EyePicture& picture,
                              const simd_float4x4& world_from_head, const WorldMoment& moment,
                              const VWSceneUniforms& uniforms, const GroundTextures& ground_textures) {
    if (!state_) { state_ = std::make_unique<State>(device_); }
    if (!state_->ready || picture.eye_count == 0U) { return false; }

    const auto vw_px = static_cast<std::uint32_t>(std::max(1.0, picture.eyes[0].viewport.width));
    const auto vh_px = static_cast<std::uint32_t>(std::max(1.0, picture.eyes[0].viewport.height));
    const std::uint32_t w = std::min<std::uint32_t>(vw_px, 1920U);
    const std::uint32_t h = std::max<std::uint32_t>(1U, (vh_px * w) / std::max<std::uint32_t>(1U, vw_px));

    const auto head_pos = world_from_head.columns[3].xyz;
    const auto head_fwd = -world_from_head.columns[2].xyz;
    const simd_float3 sun = simd_normalize(uniforms.sun_direction);
    state_->sync.sync_terrain(moment.ground, head_pos.x, head_pos.z);
    state_->sync.sync_instances(moment, head_pos.x, head_pos.y, head_pos.z, head_fwd.x, head_fwd.z, {sun.x, sun.y, sun.z});
    if (!state_->sync_gpu(device_, moment.ground.land_number())) { return false; }

    const std::size_t slot = state_->frame_idx++ % State::kFrameSlots;
    const std::size_t px_bytes = static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * picture.eye_count * 4U;
    if (state_->pixel_bufs_[slot] == nil || state_->pixel_bufs_[slot].length < px_bytes) {
        state_->pixel_bufs_[slot] = [device_ newBufferWithLength:px_bytes options:MTLResourceStorageModePrivate];
    }
    id<MTLBuffer> px_buf = state_->pixel_bufs_[slot];
    id<MTLComputeCommandEncoder> enc = px_buf != nil ? [commands computeCommandEncoder] : nil;
    if (enc == nil) { return false; }

    const float sdot = sun.x * state_->cl_sun[0] + sun.y * state_->cl_sun[1] + sun.z * state_->cl_sun[2];
    if (state_->cloud_dirty || uniforms.clouds.seed != state_->cl_seed ||
        std::fabs(uniforms.clouds.cover - state_->cl_cover) > 0.005F ||
        std::fabs(uniforms.clouds.change - state_->cl_change) > 0.02F || sdot < 0.999F) {
        state_->cl_seed = uniforms.clouds.seed; state_->cl_cover = uniforms.clouds.cover;
        state_->cl_change = uniforms.clouds.change; state_->cl_sun = {sun.x, sun.y, sun.z};
        state_->cloud_dirty = false;
        const loom_render::CloudBakeParams cp{loom_render::kCloudMapSize, uniforms.clouds.seed, uniforms.clouds.cover,
                                              uniforms.clouds.change, {sun.x, sun.y, sun.z, 0.0F}, {}};
        [enc setComputePipelineState:state_->cloud_pso];
        [enc setBytes:&cp length:sizeof(cp) atIndex:0];
        [enc setTexture:state_->cloud_map atIndex:0];
        const auto cs = static_cast<NSUInteger>(loom_render::kCloudMapSize);
        [enc dispatchThreads:MTLSizeMake(cs, cs, 1) threadsPerThreadgroup:MTLSizeMake(8, 8, 1)];
        [enc memoryBarrierWithScope:MTLBarrierScopeTextures];
    }

    const auto& pool = loom_render::LoomPassProfiler::pool_of(state_->renderer);
    [enc setComputePipelineState:state_->world_pso];
    [enc setAccelerationStructure:(__bridge id<MTLAccelerationStructure>)state_->accel.tlas_object() atBufferIndex:1];
    [enc setBuffer:state_->inst_buf offset:0 atIndex:2];
    [enc setBuffer:state_->tris_buf offset:0 atIndex:3];
    [enc setBuffer:state_->colors_buf offset:0 atIndex:4];
    [enc setBuffer:state_->terrain_buf offset:0 atIndex:5];
    [enc setBuffer:px_buf offset:0 atIndex:6];
    [enc setBuffer:state_->tri_uvs_buf offset:0 atIndex:7];
    [enc setBuffer:state_->model_atlas_buf offset:0 atIndex:8];
    ground_textures.bind(enc);
    [enc setTexture:state_->cloud_map atIndex:1];
    state_->accel.encode_resources((__bridge void*)enc);

    for (std::size_t i = 0U; i < picture.eye_count; ++i) {
        const auto& eye = picture.eyes[i];
        const auto wfe = simd_mul(world_from_head, eye.head_from_eye);
        const float fy = std::max(0.01F, eye.clip_from_eye.columns[1][1]);
        const float fx = std::max(0.01F, eye.clip_from_eye.columns[0][0]);
        const simd_float3 fwd = -wfe.columns[2].xyz + wfe.columns[0].xyz * (eye.clip_from_eye.columns[2][0] / fx) +
                                wfe.columns[1].xyz * (eye.clip_from_eye.columns[2][1] / fy);
        loom_render::RenderCamera cam{};
        cam.width = static_cast<std::int32_t>(w); cam.height = static_cast<std::int32_t>(h);
        cam.tlas_count = pool.primary_tlas_count; cam.terrain_side = pool.terrain_side;
        cam.pos = {wfe.columns[3].x, wfe.columns[3].y, wfe.columns[3].z, 1.0F / fy};
        cam.right = {wfe.columns[0].x, wfe.columns[0].y, wfe.columns[0].z, fy / fx};
        cam.up = {wfe.columns[1].x, wfe.columns[1].y, wfe.columns[1].z, uniforms.sea_level};
        cam.fwd = {fwd.x, fwd.y, fwd.z, 1.0F / static_cast<float>(w)};
        cam.sun = {sun.x, sun.y, sun.z, uniforms.time_seconds};
        cam.terrain_origin = {state_->sync.terrain_ox(), state_->sync.terrain_oz(),
                              LoomSceneSync<PoolOnlyChip>::kTerrainCell, 1.0F / LoomSceneSync<PoolOnlyChip>::kTerrainCell};
        cam.sky_horizon = {0.62F, 0.74F, 0.84F, 600.0F};
        cam.sky_zenith = {0.10F, 0.27F, 0.58F, 1.0F / 600.0F};
        cam.terrain_bounds = {pool.terrain_min_y, pool.terrain_max_y, uniforms.clouds.cover, 1.0F / static_cast<float>(h)};
        cam.inst_count = static_cast<std::int32_t>(pool.instances.size());
        cam.pixel_offset = static_cast<std::int32_t>(i * w * h);
        cam.cloud_seed = uniforms.clouds.seed; cam.cloud_side = loom_render::kCloudMapSize; cam.ground_tex_size = 1024;
        cam.cloud_pattern = {uniforms.clouds.pattern[0].x, uniforms.clouds.pattern[0].y,
                             uniforms.clouds.pattern[1].x, uniforms.clouds.pattern[1].y};
        cam.cloud_params = {uniforms.clouds.cover, uniforms.clouds.change, 1.0F / loom_render::kCloudPeriodMetres, 0.0F};
        cam.ground_params = {uniforms.ground_offset.x, uniforms.ground_offset.y, uniforms.ground_blur, 0.0F};
        [enc setBytes:&cam length:sizeof(cam) atIndex:0];
        [enc dispatchThreads:MTLSizeMake(w, h, 1) threadsPerThreadgroup:MTLSizeMake(8, 8, 1)];
    }
    [enc endEncoding];
    active_pixels_ = px_buf; active_w_ = w; active_h_ = h;
    return true;
}

void MetalRtPresenter::encode(id<MTLRenderCommandEncoder> encoder) const {
    if (active_pixels_ == nil || active_w_ == 0U || active_h_ == 0U) { return; }
    const std::array<std::uint32_t, 4> params{active_w_, active_h_, active_w_ * active_h_, 0U};
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder setFragmentBuffer:active_pixels_ offset:0 atIndex:0];
    [encoder setFragmentBytes:params.data() length:sizeof(params) atIndex:1];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
}

}  // namespace vw::client
