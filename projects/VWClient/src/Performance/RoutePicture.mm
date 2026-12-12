#include <VWClient/Performance/RoutePicture.hpp>

#include <VWClient/Land/WorldGround.hpp>
#include <VWClient/Performance/RouteView.hpp>
#include <VWClient/Terrain/PreviewTerrain.hpp>

#include <chrono>
#include <cmath>
#include <string>
#include <thread>
#include <utility>

namespace vw::client {
namespace {

constexpr float kWalkingSpeed = 1.4F;
constexpr float kFullyDarkened = 1.0F;

}  // namespace

RoutePicture::RoutePicture(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources, Size size)
    : size_(size),
      targets_(device, size),
      pipelines_(device, library, EyeTargets::formats()),
      ground_textures_(device, resources),
      even_ground_(GroundTextures::even(device)),
      clouds_(device, library),
      ground_noise_(device, library),
      terrain_(pipelines_, device, PreviewTerrain{}),
      avatars_(pipelines_, device),
      sky_(pipelines_),
      water_(pipelines_),
      names_(pipelines_, device),
      edge_shade_(pipelines_),
      hud_(pipelines_, device, size) {
    wait_for_people();
}

void RoutePicture::wait_for_people() const {
    while (!avatars_.has_looked_for_people()) {
        std::this_thread::sleep_for(std::chrono::milliseconds{10});
    }
}

void RoutePicture::encode(id<MTLCommandBuffer> commands, const RouteStop& stop, FrameParts parts,
                          double shown_at) {
    if (stop.darkness >= 1.0F) {
        parts = FrameParts::none().with(FramePart::DarkEdges);
    }
    const auto uniforms = RouteView::uniforms(stop, parts, size_);
    const auto people = people_at(stop);
    const bool has_hud = stop.has_hud && parts.has(FramePart::Hud);
    clouds_.update(commands, uniforms.clouds);
    if (parts.has(FramePart::People)) {
        // Nobody looks at the pictures while they move, so all may share the memory.
        const auto prepare = [&](std::span<const AvatarPose> who) {
            avatars_.prepare(commands, who, WorldGround{},
                             {.eye = uniforms.views[0].eye_position,
                              .bounds = ViewBounds{uniforms.views},
                              .scene = uniforms,
                              .slot = 0,
                              .shown_at = shown_at});
        };
        if (std::exchange(last_stop_, &stop) != &stop) {
            // Other people, not the same ones who jumped here from the stop before.
            prepare({});
        }
        prepare(people);
    }
    if (has_hud) {
        hud_.prepare(commands, stop, uniforms, people, terrain_);
    }
    id<MTLRenderCommandEncoder> encoder = targets_.begin(commands, uniforms);
    (parts.has(FramePart::GroundPictures) ? ground_textures_ : even_ground_).bind(encoder);
    clouds_.bind(encoder);
    ground_noise_.bind(encoder);

    if (parts.has(FramePart::Land)) {
        terrain_.encode(encoder);
    }
    if (parts.has(FramePart::People)) {
        avatars_.encode(encoder);
    }
    if (parts.has(FramePart::Sky)) {
        sky_.encode(encoder);
    }
    if (parts.has(FramePart::Water)) {
        water_.encode(encoder);
    }
    if (stop.has_hud && parts.has(FramePart::Names)) {
        PlateCover nothing;
        names_.encode(encoder, avatars_.placed(),
                      {.world_from_head = RouteView::world_from_head(stop),
                       .bounds = ViewBounds{uniforms.views},
                       .cover = nothing,
                       .slot = 0});
    }
    if (parts.has(FramePart::DarkEdges) && stop.is_walking) {
        edge_shade_.encode(encoder, -RouteView::turned(stop).columns[2].xyz, kFullyDarkened, stop.darkness);
    }
    if (has_hud) {
        hud_.encode(encoder, stop);
    }
    [encoder endEncoding];
}

/// In rows before the player, the nearest 2.5 m away, as in a lively place.
std::vector<AvatarPose> RoutePicture::people_at(const RouteStop& stop) {
    constexpr float kGap = 1.6F;
    constexpr std::size_t kPerRow = 10;
    const auto turn = RouteView::turned(stop);
    const auto ahead = simd_normalize(simd_float3{-turn.columns[2].x, 0, -turn.columns[2].z});
    const auto right = simd_normalize(simd_float3{turn.columns[0].x, 0, turn.columns[0].z});
    std::vector<AvatarPose> people;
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
