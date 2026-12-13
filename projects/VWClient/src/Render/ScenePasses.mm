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
    return scene.parts.has(FramePart::KeptGround) ? LandPass::Look::Kept : LandPass::Look::WorkedOut;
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
    // How much of half the height a metre fills that is one metre away.
    const auto up = simd_transpose(views[0].projection_from_world).columns[1].xyz;
    return {{sight.eye.x, sight.eye.y, sight.eye.z},
            std::span{eyes}.first(sight.eye_count),
            simd_length(up) * sight.pixels_high / 2.0F};
}

void ScenePasses::prepare(id<MTLCommandBuffer> commands, const Scene& scene, const Sight& sight) {
    const auto& graphics = scene.graphics;
    clouds_.update(commands, sight.uniforms.clouds, graphics.step(GraphicsKind::Sky));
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
                          .has_fine_details = scene.parts.has(FramePart::FineDetails)});
    }
    const bool has_things = scene.things != nullptr && scene.parts.has(FramePart::Things);
    things_.prepare({has_things ? *scene.things : ThingsMoment{}, scene.models}, scene.scene, view_from(sight),
                    sight.memory);
    things_.prepare_shadows(scene.ground,
                            {sight.uniforms.sun_direction, sight.eye, sight.bounds, graphics.has_shadows()},
                            sight.memory);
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
        if (trial_order == 0) {
            things_.encode_shadows(encoder);
        }
    }
    const PreviewPass::Sight preview_sight{scene.preview, scene.scene, sight.eye, sight.bounds};
    const auto draw_sky = [&] {
        if (scene.parts.has(FramePart::Sky)) {
            sky_.encode(encoder, graphics.step(GraphicsKind::Sky), scene.painted.has(FramePart::Sky));
        }
    };
    const bool has_people = scene.parts.has(FramePart::People);
    const bool people_painted = scene.painted.has(FramePart::People);
    using Share = PeoplePass::Share;
    if (trial_order == 0) {
        if (has_people) {
            avatars_.encode(encoder, people_painted);
        }
        things_.encode(encoder);
        preview_.encode(encoder, preview_sight);
        draw_sky();
    } else {
        if (has_people) {
            avatars_.encode_share(encoder, people_painted, Share::Solid);
        }
        things_.encode(encoder);
        preview_.encode(encoder, preview_sight);
        draw_sky();
        if (has_people && trial_order == 1) {
            avatars_.encode_share(encoder, people_painted, Share::Cut);
        }
        if (trial_order != 3) {
            things_.encode_shadows(encoder);
            avatars_.encode_shadows(encoder);
        }
        if (has_people && trial_order >= 2) {
            avatars_.encode_share(encoder, people_painted, Share::Cut);
        }
        if (has_people) {
            avatars_.encode_share(encoder, people_painted, Share::Soft);
        }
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
