#include <VWClient/Map/OwnLandPass.hpp>

#include <VWClient/Map/MapPictures.hpp>
#include <VWClientCore/Map/TileBounds.hpp>
#include <VWClientCore/World/Scene.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <cmath>
#include <cstring>
#include <numbers>

namespace vw::client {

namespace {

static_assert(sizeof(VWMapArea::rows) == sizeof(land::TileSet{}.rows()));

land::TileSet own_tiles(std::span<const land::OwnArea> areas, const land::CityPlace& city) {
    land::TileSet tiles;
    for (const auto& area : areas) {
        if (area.place == city) {
            tiles = tiles | area.tiles;
        }
    }
    return tiles;
}

}  // namespace

OwnLandPass::OwnLandPass(id<MTLLibrary> library)
    : pipeline_(MapPictures::make_pipeline(library, @"map_area_vertex", @"map_area_fragment",
                                           MapPictures::Laying::OverOthers)) {}

void OwnLandPass::encode(id<MTLRenderCommandEncoder> encoder, std::span<const land::OwnArea> areas,
                         const VWMapSheet& sheet, const wire::WorldPosition& middle,
                         float pixels) const {
    constexpr auto kTile = static_cast<float>(land::Tile::kSizeMetres);
    [encoder setRenderPipelineState:pipeline_];
    [encoder setVertexBytes:&sheet length:sizeof(sheet) atIndex:VWMapBufferIndexSheet];
    const Scene scene{middle};
    for (const auto& area : areas) {
        const auto bounds = TileBounds::of(area.tiles);
        if (!bounds) {
            continue;
        }
        const things::CityFrame city{area.place};
        const auto on_map = [&](float x, float z) {
            const auto place = scene.from(city.on_ground(x, z));
            return simd_float2{place.x(), place.z()};
        };
        constexpr auto kSide = static_cast<float>(land::CityPlace::kSizeMetres);
        const auto corner = on_map(0.0F, 0.0F);
        const auto& [lowest, highest] = *bounds;
        VWMapArea shape{.city = corner,
                        .along_x = (on_map(kSide, 0.0F) - corner) / kSide,
                        .along_z = (on_map(0.0F, kSide) - corner) / kSide,
                        .lowest = simd_float2{static_cast<float>(lowest.x), static_cast<float>(lowest.z)} * kTile,
                        .highest = simd_float2{static_cast<float>(highest.x + 1),
                                               static_cast<float>(highest.z + 1)} * kTile,
                        .tile = kTile,
                        .pixel = sheet.metres / pixels,
                        .is_shared = area.group.has_value()};
        const auto centre = (shape.lowest + shape.highest) / 2;
        const auto from_middle = simd_length(shape.city + shape.along_x * centre.x + shape.along_z * centre.y) -
                                 simd_length(shape.highest - shape.lowest) / 2;
        if (from_middle > sheet.metres * std::numbers::sqrt2_v<float> / 2) {
            continue;
        }
        std::memcpy(shape.rows, area.tiles.rows().data(), sizeof(shape.rows));
        std::memcpy(shape.own_rows, own_tiles(areas, area.place).rows().data(),
                    sizeof(shape.own_rows));
        [encoder setVertexBytes:&shape length:sizeof(shape) atIndex:VWMapBufferIndexArea];
        [encoder setFragmentBytes:&shape length:sizeof(shape) atIndex:VWMapBufferIndexArea];
        [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
    }
}

}  // namespace vw::client
