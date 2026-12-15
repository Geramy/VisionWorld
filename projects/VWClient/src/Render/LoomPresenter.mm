#include <VWClient/Render/LoomPresenter.hpp>

#include <VWClient/Graphics/GraphicsSettings.hpp>
#include <VWClientCore/Loose/LooseScene.hpp>
#include <VWClientCore/World/FrameTurn.hpp>
#include <VWLoomRender/Backend/LoomWorldRenderer.hpp>
#include <VWLoose/Things/ThingBodyId.hpp>
#include <VWPhysics/Backends/Loom/MetalChip.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <string_view>
#include <vector>

namespace vw::client {
namespace {

using namespace loom_render;

TriColor color_from_form(const things::ThingForm& form) {
    const float r = static_cast<float>((form.color >> 16U) & 0xFFU) / 255.0F;
    const float g = static_cast<float>((form.color >> 8U) & 0xFFU) / 255.0F;
    const float b = static_cast<float>(form.color & 0xFFU) / 255.0F;
    const float gloss = form.material == things::Material::Glass ? 0.90F
                        : form.material == things::Material::Metal ? 0.70F
                                                                   : 0.28F;
    return {r, g, b, gloss};
}

std::array<float, 4> mul_quat(const std::array<float, 4>& a, const std::array<float, 4>& b) {
    return {a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1],
            a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0],
            a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3],
            a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2]};
}

}  // namespace

struct LoomPresenter::State {
    static constexpr int kTerrainSide = 64;
    static constexpr float kTerrainCell = 3.0F;

    explicit State(std::string folder) : chip(std::move(folder)), renderer(chip) {
        ready = chip.is_ready() && renderer.load_kernel("LoomWorldTrace");
        if (ready) {
            box_blas = renderer.add_primitive(things::Shape::Box);
            ball_blas = renderer.add_primitive(things::Shape::Ball);
        }
    }

    BlasHandle blas_for(const things::ThingForm& form, const loose::ModelMeshBank* meshes,
                        bool& use_override) {
        if (form.model && meshes != nullptr) {
            const auto it = model_blas.find(form.model->file);
            if (it != model_blas.end()) {
                use_override = false;
                return it->second;
            }
            if (auto entry = meshes->peek(form.model->file)) {
                std::vector<std::string_view> names;
                names.reserve(entry->parts.size());
                for (const auto& p : entry->parts) { names.push_back(p.name); }
                const auto h = renderer.add_mesh(entry->points, entry->indices, entry->tri_parts, names, false);
                if (h.valid()) {
                    model_blas.emplace(form.model->file, h);
                    use_override = false;
                    return h;
                }
            }
        }
        use_override = true;
        return form.shape == things::Shape::Ball ? ball_blas : box_blas;
    }

    void update_terrain(const WorldGround& ground, simd_float3 eye) {
        const float dx = eye.x - terrain_cx;
        const float dz = eye.z - terrain_cz;
        if (terrain_ready && ground.land_number() == land_number && (dx * dx + dz * dz) < 64.0F) {
            return;
        }
        terrain_cx = std::floor(eye.x / kTerrainCell) * kTerrainCell;
        terrain_cz = std::floor(eye.z / kTerrainCell) * kTerrainCell;
        terrain_ox = terrain_cx - 0.5F * static_cast<float>(kTerrainSide - 1) * kTerrainCell;
        terrain_oz = terrain_cz - 0.5F * static_cast<float>(kTerrainSide - 1) * kTerrainCell;
        heights.resize(static_cast<std::size_t>(kTerrainSide * kTerrainSide));
        for (int gz = 0; gz < kTerrainSide; ++gz) {
            const float z = terrain_oz + static_cast<float>(gz) * kTerrainCell;
            for (int gx = 0; gx < kTerrainSide; ++gx) {
                const float x = terrain_ox + static_cast<float>(gx) * kTerrainCell;
                const auto h = ground.height_at(x, z);
                heights[static_cast<std::size_t>(gz * kTerrainSide + gx)] =
                    h.value_or(ground.sea_level() - 2.0F);
            }
        }
        renderer.set_terrain_grid(heights, kTerrainSide);
        land_number = ground.land_number();
        terrain_ready = true;
    }

    physics::MetalChip chip;
    LoomWorldRenderer<physics::MetalChip> renderer;
    bool ready = false;
    BlasHandle box_blas{};
    BlasHandle ball_blas{};
    std::map<Sha256::Digest, BlasHandle> model_blas;
    std::vector<float> heights;
    std::vector<InstanceSpec> specs;
    std::uint64_t land_number = 0;
    float terrain_cx = 0.0F, terrain_cz = 0.0F, terrain_ox = 0.0F, terrain_oz = 0.0F;
    bool terrain_ready = false;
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

    // Cap internal Loom resolution cleanly to keep 90-120+ FPS even on Retina displays.
    const auto vw_px = static_cast<NSUInteger>(std::max(1.0, picture.eyes[0].viewport.width));
    const auto vh_px = static_cast<NSUInteger>(std::max(1.0, picture.eyes[0].viewport.height));
    const NSUInteger w = std::min<NSUInteger>(vw_px, 1920U);
    const NSUInteger h = std::max<NSUInteger>(1U, (vh_px * w) / std::max<NSUInteger>(vw_px, 1U));
    if (frames_ == nil || tex_w_ != w || tex_h_ != h || frames_.arrayLength != picture.eye_count) {
        MTLTextureDescriptor* desc = [MTLTextureDescriptor
            texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm_sRGB
                                         width:w height:h mipmapped:NO];
        desc.textureType = MTLTextureType2DArray;
        desc.arrayLength = picture.eye_count;
        desc.usage = MTLTextureUsageShaderRead;
        frames_ = [device_ newTextureWithDescriptor:desc];
        tex_w_ = w;
        tex_h_ = h;
    }

    state_->update_terrain(moment.ground, world_from_head.columns[3].xyz);

    state_->specs.clear();
    const auto scene_turn_inv = FrameTurn::of(moment.scene.frame()).back();
    std::map<physics::BodyId, const ShownThing*> loose_map;
    for (const auto& item : moment.loose) { loose_map.emplace(item.thing, &item); }

    if (moment.things != nullptr) {
        moment.things->for_each([&](const land::CityPlace& city, const things::Thing& thing) {
            bool use_ov = true;
            const auto blas = state_->blas_for(thing.form, moment.meshes, use_ov);
            if (!blas.valid()) { return; }
            const auto sz = thing.form.size.metres();
            std::array<float, 3> pos{};
            std::array<float, 4> rot{0, 0, 0, 1};
            if (thing.hold == things::Hold::Loose) {
                const auto bid = loose::body_id_of(thing.id);
                const auto it = bid ? loose_map.find(*bid) : loose_map.end();
                if (it != loose_map.end()) {
                    const auto p = moment.scene.from(position_of(it->second->place));
                    const auto t = (scene_turn_inv * it->second->turn).normalized();
                    pos = {p.x(), p.y(), p.z()};
                    rot = {t.x, t.y, t.z, t.w};
                    loose_map.erase(it);
                } else {
                    return;
                }
            } else {
                const things::CityFrame cf{city};
                const auto p = moment.scene.from(cf.world(thing.pose.place));
                const auto ft = FrameTurn::between(moment.scene.frame(), cf.axes());
                const auto tr = thing.pose.turn.rotation();
                pos = {p.x(), p.y(), p.z()};
                rot = mul_quat({ft.x, ft.y, ft.z, ft.w}, {tr.x, tr.y, tr.z, tr.w});
            }
            state_->specs.push_back({blas, pos, rot, {sz.x, sz.y, sz.z}, color_from_form(thing.form), use_ov});
        });
    }
    for (const auto& [bid, item] : loose_map) {
        static_cast<void>(bid);
        if (const auto form = LooseScene::form_for(item->kind)) {
            bool use_ov = true;
            const auto blas = state_->blas_for(*form, moment.meshes, use_ov);
            const auto p = moment.scene.from(position_of(item->place));
            const auto t = (scene_turn_inv * item->turn).normalized();
            const auto sz = form->size.metres();
            state_->specs.push_back({blas, {p.x(), p.y(), p.z()}, {t.x, t.y, t.z, t.w},
                                     {sz.x, sz.y, sz.z}, color_from_form(*form), use_ov});
        }
    }
    state_->renderer.set_instances(state_->specs);

    const simd_float3 sun = simd_normalize(uniforms.sun_direction);
    for (std::size_t i = 0; i < picture.eye_count; ++i) {
        const auto& eye = picture.eyes[i];
        const auto wfe = simd_mul(world_from_head, eye.head_from_eye);
        const float fy = std::max(0.01F, eye.clip_from_eye.columns[1][1]);
        const float fx = std::max(0.01F, eye.clip_from_eye.columns[0][0]);
        RenderCamera cam{};
        cam.width = static_cast<std::int32_t>(w);
        cam.height = static_cast<std::int32_t>(h);
        cam.pos = {wfe.columns[3].x, wfe.columns[3].y, wfe.columns[3].z, 1.0F / fy};
        cam.right = {wfe.columns[0].x, wfe.columns[0].y, wfe.columns[0].z, fy / fx};
        cam.up = {wfe.columns[1].x, wfe.columns[1].y, wfe.columns[1].z, uniforms.sea_level};
        cam.fwd = {-wfe.columns[2].x, -wfe.columns[2].y, -wfe.columns[2].z, 1.0F};
        cam.sun = {sun.x, sun.y, sun.z, uniforms.time_seconds};
        cam.terrain_origin = {state_->terrain_ox, state_->terrain_oz,
                              State::kTerrainCell, 1.0F / State::kTerrainCell};
        cam.sky_horizon = {0.72F, 0.84F, 0.96F, 260.0F};
        cam.sky_zenith = {0.14F, 0.38F, 0.78F, 0.0F};

        double gpu_ms = 0.0;
        if (!state_->renderer.render(cam, gpu_ms)) { return false; }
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
