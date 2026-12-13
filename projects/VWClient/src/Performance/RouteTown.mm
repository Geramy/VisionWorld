#include <VWClient/Performance/RouteTown.hpp>

#include <VWClient/Terrain/PreviewTerrain.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Things/CityFrame.hpp>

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

wire::WorldPosition RouteTown::origin() {
    return {0, 0, wire::Vec3{512.0F, 0.0F, 512.0F}};
}

ThingsMoment RouteTown::around(const RouteStop& stop, float metres) {
    constexpr float kTileMetres = 32.0F;
    constexpr float kGap = 3.2F;
    constexpr std::uint32_t kPerRow = 10;
    std::map<things::ThingSquare, std::vector<things::Thing>> squares;
    std::uint32_t count = 0;
    for (float z = -metres; z < metres; z += kTileMetres) {
        for (float x = -metres; x < metres; x += kTileMetres) {
            for (std::uint32_t i = 0; i < kPerTile; ++i) {
                const auto at_x = stop.x + x + static_cast<float>(i % kPerRow) * kGap;
                const auto at_z = stop.z + z + static_cast<float>(i / kPerRow) * kGap;
                const auto ground = PreviewTerrain::surface_at(at_x, at_z).position.y;
                const auto place = moved_by(origin(), {at_x, ground + 0.5F, at_z});
                const auto city = land::CityPlace::containing(place);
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
