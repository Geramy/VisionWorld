#include <VWClient/Map/OwnLandPass.hpp>

#include <VWClient/Map/MapPictures.hpp>
#include <VWClientCore/Map/TileBounds.hpp>

#include <cmath>
#include <cstring>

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
    for (const auto& area : areas) {
        const auto bounds = TileBounds::of(area.tiles);
        if (!bounds) {
            continue;
        }
        const auto city = offset_between(
            middle, wire::WorldPosition{area.place.x, area.place.z, wire::Vec3{0, 0, 0}});
        const auto& [lowest, highest] = *bounds;
        VWMapArea shape{.city = {city.x(), city.z()},
                        .lowest = simd_float2{static_cast<float>(lowest.x), static_cast<float>(lowest.z)} * kTile,
                        .highest = simd_float2{static_cast<float>(highest.x + 1),
                                               static_cast<float>(highest.z + 1)} * kTile,
                        .tile = kTile,
                        .pixel = sheet.metres / pixels,
                        .is_shared = area.group.has_value()};
        const auto from_middle = simd_abs(shape.city + (shape.lowest + shape.highest) / 2) -
                                 (shape.highest - shape.lowest) / 2;
        if (simd_reduce_max(from_middle) > sheet.metres / 2) {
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
