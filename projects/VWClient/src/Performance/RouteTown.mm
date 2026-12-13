#include <VWClient/Performance/RouteTown.hpp>

#include <VWClient/Performance/RouteLand.hpp>
#include <VWClient/Terrain/PreviewTerrain.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Land/CityGrid.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <cmath>
#include <cstdint>
#include <map>
#include <memory>
#include <vector>

namespace vw::client {
namespace {

constexpr std::uint32_t kPerTile = 100;
/// Most of the triangles are in these, with 960 each. The others have 128 or fewer.
constexpr std::uint32_t kBallsPerTile = 45;

things::ThingForm form_of(std::uint32_t number) {
    constexpr std::uint32_t kColors[] = {0xFF'FF'FF, 0xD9'3A'32, 0xF4'CF'3A, 0x3B'6F'D4};
    const auto shape = number % kPerTile < kBallsPerTile
                           ? things::Shape::Ball
                           : things::kShapes[number % things::kShapes.size()].shape;
    return {.shape = shape,
            .material = things::kMaterials[number / 3 % things::kMaterials.size()].material,
            .color = kColors[number % 4],
            .size = things::ThingSize::cube(static_cast<std::int32_t>(600 + number % 5 * 350))};
}

}  // namespace

Scene RouteTown::scene() {
    return RouteLand::scene();
}

ThingsMoment RouteTown::around(const RouteStop& stop, float metres) {
    return around(scene(), [](float x, float z) { return PreviewTerrain::surface_at(x, z).position.y; },
                  stop.x, stop.z, metres);
}

ThingsMoment RouteTown::around(const Scene& scene, const std::function<float(float x, float z)>& ground,
                               float middle_x, float middle_z, float metres) {
    constexpr float kTileMetres = 32.0F;
    constexpr float kGap = 3.2F;
    constexpr std::uint32_t kPerRow = 10;
    std::map<things::ThingSquare, std::vector<things::Thing>> squares;
    std::uint32_t count = 0;
    const land::CityGrid cities{land::CityPlace::facing_north(scene.origin())};
    const auto column_of = [](float along) {
        return static_cast<std::int32_t>(std::floor(along / land::CityPlace::kSizeMetres + 0.5F));
    };
    for (float z = -metres; z < metres; z += kTileMetres) {
        for (float x = -metres; x < metres; x += kTileMetres) {
            for (std::uint32_t i = 0; i < kPerTile; ++i) {
                const auto at_x = middle_x + x + static_cast<float>(i % kPerRow) * kGap;
                const auto at_z = middle_z + z + static_cast<float>(i / kPerRow) * kGap;
                const auto place = scene.at({at_x, ground(at_x, at_z) + 0.5F, at_z});
                const auto city = cities.at(column_of(at_x), column_of(at_z));
                const things::ThingPose pose{
                    .place = things::ThingPlace::at(things::CityFrame{city}.local(place)),
                    .turn = things::ThingTurn::about_up(static_cast<float>(i))};
                squares[things::ThingSquare::containing(city, pose.place)].push_back(
                    {.id = ThingId{++count}, .form = form_of(i), .pose = pose});
            }
        }
    }
    ThingsMoment moment;
    for (auto& [square, things] : squares) {
        moment.squares[square] =
            std::make_shared<const std::vector<things::Thing>>(std::move(things));
    }
    return moment;
}

}  // namespace vw::client
