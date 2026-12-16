#include <VWClient/Render/ScenePasses.hpp>

#include <VWClient/Terrain/PreviewTerrain.hpp>

#include <array>
#include <bit>

namespace vw::client {
namespace {

LandPass::Look look_of_land(const ScenePasses::Scene& scene) {
    if (scene.painted.has(FramePart::Land)) {
        return LandPass::Look::Painted;
    }
    if (!scene.parts.has(FramePart::KeptGround)) {
        return LandPass::Look::WorkedOut;
    }
    return scene.parts.has(FramePart::SoftLand) ? LandPass::Look::Kept : LandPass::Look::KeptWhole;
}

/// So many pixels cover a metre that is one metre away.
float pixels_per_metre(const ScenePasses::Sight& sight) {
    // How much of half the height it fills.
    const auto up = simd_transpose(sight.uniforms.views[0].projection_from_world).columns[1].xyz;
    return simd_length(up) * sight.pixels_high / 2.0F;
}

}  // namespace

ScenePasses::ScenePasses(const PipelineFactory& factory, id<MTLDevice> device)
    : clouds_(device, factory.library()),
      ground_noise_(device, factory.library()),
      kept_ground_(device, factory.library()),
      terrain_(factory, device, PreviewTerrain{}),
      land_(factory, device),
      far_land_(factory, device),
      avatars_(factory, device),
      things_(factory, device),
      sky_(factory),
      water_(factory),
      borders_(factory, device, BorderPass::kWallMetres),
      goal_mark_(factory, device, BorderPass::kMarkMetres),
      preview_(factory, device),
      names_(factory, device),
      speech_(factory, device) {}

SceneView ScenePasses::view_from(const Sight& sight) {
    const auto& views = sight.uniforms.views;
    const std::array eyes{std::bit_cast<SceneView::Matrix>(views[0].projection_from_world),
                          std::bit_cast<SceneView::Matrix>(views[1].projection_from_world)};
    return {{sight.eye.x, sight.eye.y, sight.eye.z},
            std::span{eyes}.first(sight.eye_count),
            pixels_per_metre(sight)};
}

void ScenePasses::prepare(id<MTLCommandBuffer> commands, const Scene& scene, const Sight& sight) {
    const auto& graphics = scene.graphics;
    clouds_.update(commands, sight.uniforms, graphics.step(GraphicsKind::Sky));
    keep_ground(commands, scene, sight);
    if (scene.parts.has(FramePart::People)) {
        avatars_.prepare(commands, scene.people, scene.ground,
                         {.eye = sight.eye,
                          .bounds = sight.bounds,
                          .scene = sight.uniforms,
                          .memory = sight.memory,
                          .shown_at = sight.shown_at,
                          .own = scene.own_figure,
                          .body = scene.own_body,
                          .things = scene.in_the_way,
                          .graphics = graphics,
                          .skins = scene.skins,
                          .has_fine_details = scene.parts.has(FramePart::FineDetails),
                          .pixels_per_metre = pixels_per_metre(sight) * sight.finer_people});
    }
    const bool has_things = scene.things != nullptr && scene.parts.has(FramePart::Things);
    things_.prepare(commands,
                    {has_things ? *scene.things : ThingsMoment{}, scene.models,
                     scene.parts.has(FramePart::Things) ? scene.loose : std::span<const ShownThing>{},
                     scene.anims, scene.meshes, scene.anim_time_sec},
                    scene.scene, view_from(sight), sight.uniforms, sight.memory);
    if (sight.uniforms.shadow_strength <= 0.0F) {
        things_.prepare_shadows(scene.ground,
                                {sight.uniforms.sun_direction, graphics.has_shadows()},
                                sight.memory);
    }
}

bool ScenePasses::keep_ground(id<MTLCommandBuffer> commands, const Scene& scene, const Sight& sight) {
    const auto* land = scene.ground.server_land();
    return land == nullptr || !scene.parts.has(FramePart::KeptGround) ||
           kept_ground_.update(commands, *land, scene.ground.placed_land(),
                               {scene.scene, sight.eye, sight.uniforms.ground_offset}, {scene.ground_textures, ground_noise_, scene.graphics.ground_points()});
}

void ScenePasses::encode(id<MTLRenderCommandEncoder> encoder, const Scene& scene,
                         const Sight& sight, PlateCover& cover) {
    const auto& graphics = scene.graphics;
    const LandSight from{sight.eye, sight.bounds, graphics.nearness()};
    scene.ground_textures.bind(encoder, graphics.ground_reads());
    clouds_.bind(encoder);
    ground_noise_.bind(encoder);
    things_.bind_shadow_map(encoder);
    if (scene.parts.has(FramePart::Land)) {
        if (const auto* land = scene.ground.server_land()) {
            kept_ground_.bind(encoder);
            land_.encode(encoder, scene.ground.placed_land(), from, look_of_land(scene), kept_ground_);
            if (const auto* far = scene.ground.far_land()) {
                far_land_.encode(encoder, {*far, *land, scene.ground.scene(), scene.ground.land_number()}, from,
                                 scene.painted.has(FramePart::FarLand));
            }
        } else {
            terrain_.encode(encoder);
        }
    }
    // All that is solid first, then what lies on it. The chip works out only what is in front, but for
    // something that blends it has to finish what is behind, also where somebody covers both later.
    const bool has_people = scene.parts.has(FramePart::People);
    const bool is_people_painted = scene.painted.has(FramePart::People);
    if (has_people) {
        avatars_.encode(encoder, is_people_painted);
    }
    things_.encode(encoder);
    const PreviewPass::Sight preview_sight{scene.preview, scene.scene, sight.eye, sight.bounds};
    preview_.encode(encoder, preview_sight);
    if (scene.parts.has(FramePart::Sky)) {
        sky_.encode(encoder, scene.painted.has(FramePart::Sky));
    }
    if (scene.parts.has(FramePart::Land) && sight.uniforms.shadow_strength <= 0.0F) {
        things_.encode_shadows(encoder);
    }
    if (has_people) {
        avatars_.encode_shadows(encoder);
        avatars_.encode_soft(encoder, is_people_painted);
    }
    if (scene.parts.has(FramePart::Water)) {
        const bool is_painted = scene.painted.has(FramePart::Water);
        const auto step = graphics.step(GraphicsKind::Water);
        water_.encode(encoder, step, is_painted);
        if (scene.ground.server_land() != nullptr) {
            water_.encode_rivers(encoder, scene.ground.placed_land(), far_land_.shown(), sight.bounds,
                                 step, is_painted);
        }
    }
    borders_.encode(encoder, scene.borders);
    goal_mark_.encode(encoder, scene.goal_mark);
    things_.encode_see_through(encoder);
    preview_.encode_see_through(encoder, preview_sight);
    if (scene.parts.has(FramePart::Names)) {
        const PlateSight plates{sight.world_from_head, sight.bounds, cover, sight.memory};
        if (scene.speech != nullptr) {
            speech_.place(avatars_.placed(), *scene.speech, plates);
        }
        names_.encode(encoder, avatars_.placed(), plates);
        if (scene.speech != nullptr) {
            speech_.encode(encoder, sight.memory);
        }
    }
}

}  // namespace vw::client
