#include <VWClient/Performance/RoutePicture.hpp>

#include <VWClient/Performance/RouteTown.hpp>
#include <VWClient/Performance/RouteView.hpp>

#include <chrono>
#include <cmath>
#include <string>
#include <thread>
#include <utility>

namespace vw::client {
namespace {

constexpr float kWalkingSpeed = 1.4F;
constexpr float kFullyDarkened = 1.0F;
/// The picture of the route is as sharp everywhere, and that of a headset so many times as sharp
/// in its middle. People cost as much as there.
constexpr float kSharperMiddle = 2.31F;

}  // namespace

RoutePicture::RoutePicture(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources, Size size)
    : size_(size),
      targets_(device, size),
      pipelines_(device, library, EyeTargets::formats()),
      ground_textures_(device, resources),
      even_ground_(GroundTextures::even(device)),
      server_land_(RouteLand::make(device)),
      far_land_(RouteLand::make_with_far_land(device)),
      memory_(device),
      scene_(pipelines_, device),
      edge_shade_(pipelines_),
      hud_(pipelines_, device, size),
      signs_(pipelines_, device) {
    wait_for_people();
}

void RoutePicture::wait_for_people() const {
    while (!scene_.avatars().has_looked_for_people()) {
        std::this_thread::sleep_for(std::chrono::milliseconds{10});
    }
}

void RoutePicture::encode(id<MTLCommandBuffer> commands, const RouteStop& stop, FrameParts parts,
                          double shown_at) {
    if (stop.darkness >= 1.0F) {
        parts = FrameParts::none().with(FramePart::DarkEdges);
    }
    auto uniforms = RouteView::uniforms(stop, parts, size_);
    uniforms.ground_blur = graphics_.ground_blur();
    auto people = people_at(stop);
    for (std::size_t i = 0; i < people.size() && !extras_.looks.empty(); ++i) {
        people[i].look = extras_.looks[i % extras_.looks.size()];
    }
    const bool has_hud = stop.has_hud && parts.has(FramePart::Hud);
    ScenePasses::Scene scene{
        .people = {},
        .ground = ground_of(stop),
        .ground_textures = parts.has(FramePart::GroundPictures) ? ground_textures_ : even_ground_,
        .parts = stop.has_hud ? parts : parts.without(FramePart::Names),
        .graphics = graphics_};
    const ViewBounds bounds{uniforms.views};
    const ScenePasses::Sight sight{.uniforms = uniforms,
                                   .bounds = bounds,
                                   .world_from_head = RouteView::world_from_head(stop),
                                   .eye = uniforms.views[0].eye_position,
                                   .pixels_high = targets_.points_high(),
                                   .finer_people = kSharperMiddle,
                                   .eye_count = 2,
                                   .memory = memory_,
                                   .shown_at = shown_at};
    if (std::exchange(last_stop_, &stop) != &stop) {
        // Other people, not the same ones who jumped here from the stop before.
        // Their work is none of what is measured.
        id<MTLCommandBuffer> before = [commands.commandQueue commandBuffer];
        memory_.begin_frame(before);
        scene_.prepare(before, scene, sight);
        while (!scene_.keep_ground(before, scene, sight)) {
        }
        [before commit];
        [before waitUntilCompleted];
    }
    if (stop.is_built_up && parts.has(FramePart::Things)) {
        if (extras_.town == nullptr && town_.squares.empty()) {
            constexpr float kSeenMetres = 256.0F;
            town_ = RouteTown::around(stop, kSeenMetres);
        }
        scene.things = extras_.town != nullptr ? extras_.town : &town_;
        scene.models = extras_.models;
        scene.scene = RouteTown::scene();
    }
    scene.people = people;
    scene.skins = extras_.skins;
    // Several pictures may lie in the same commands, and then they share one frame's memory.
    if (std::exchange(last_commands_, commands) != commands) {
        memory_.begin_frame(commands);
    }
    scene_.prepare(commands, scene, sight);
    if (has_hud) {
        hud_.prepare(commands, stop, uniforms, people, scene_.built_in());
    }
    id<MTLRenderCommandEncoder> encoder = targets_.begin(commands, uniforms);
    PlateCover nothing;
    scene_.encode(encoder, scene, sight, nothing);
    if (parts.has(FramePart::DarkEdges) && stop.is_walking) {
        edge_shade_.encode(encoder, -RouteView::turned(stop).columns[2].xyz, kFullyDarkened, stop.darkness);
    }
    if (stop.has_waypoints && parts.has(FramePart::Hud)) {
        signs_.encode(encoder, stop);
    }
    if (has_hud) {
        hud_.encode(encoder, stop);
    }
    [encoder endEncoding];
}

const WorldGround& RoutePicture::ground_of(const RouteStop& stop) const {
    switch (stop.land) {
        case RouteStop::Land::BuiltIn: return built_in_;
        case RouteStop::Land::Server: return server_land_;
        case RouteStop::Land::ServerAndFar: return far_land_;
    }
    return built_in_;
}

/// In rows before the player, the nearest 2.5 m away, as in a lively place.
std::vector<AvatarPose> RoutePicture::people_at(const RouteStop& stop) {
    constexpr float kGap = 1.6F;
    constexpr std::size_t kPerRow = 10;
    const auto turn = RouteView::turned(stop);
    const auto ahead = simd_normalize(simd_float3{-turn.columns[2].x, 0, -turn.columns[2].z});
    const auto right = simd_normalize(simd_float3{turn.columns[0].x, 0, turn.columns[0].z});
    std::vector<AvatarPose> people;
    if (stop.face_metres > 0.0F) {
        const auto at = simd_float3{stop.x, 0, stop.z} + ahead * stop.face_metres;
        people.push_back({.player = PlayerId{1},
                          .offset = {at.x, 0, at.z},
                          .yaw = std::atan2(ahead.x, ahead.z),
                          .name = "Person 1"});
    }
    for (std::size_t i = 0; i < stop.people; ++i) {
        const auto row = static_cast<float>(i / kPerRow);
        const auto place = static_cast<float>(i % kPerRow) - 4.5F + 0.4F * std::sin(row * 5.0F);
        const auto at = simd_float3{stop.x, 0, stop.z} + ahead * (2.5F + row * kGap) + right * (place * kGap);
        people.push_back({.player = PlayerId{i + 1},
                          .offset = {at.x, 0, at.z},
                          .yaw = static_cast<float>(i),
                          .metres_per_second = i % 3 == 0 ? kWalkingSpeed : 0.0F,
                          .stride = static_cast<float>(i),
                          .name = "Person " + std::to_string(i + 1)});
    }
    return people;
}

}  // namespace vw::client
