#include <VWClient/Map/MapCitiesPass.hpp>

#include <VWClient/Map/MapPictures.hpp>

#include <algorithm>

namespace vw::client {
namespace {

static_assert(VWMapCitiesPerSide == CityMap::kPerSide);
static_assert(VWMapCityUnknown == static_cast<int>(CityLook::Unknown) &&
              VWMapCityFree == static_cast<int>(CityLook::Free) &&
              VWMapCityPartlyFree == static_cast<int>(CityLook::PartlyFree) &&
              VWMapCityTaken == static_cast<int>(CityLook::Taken) &&
              VWMapCityOwn == static_cast<int>(CityLook::Own) &&
              VWMapCityForAll == static_cast<int>(CityLook::KeptForAll));

/// Metal takes no more without a buffer.
static_assert(sizeof(VWMapCities) <= 4096);

}  // namespace

MapCitiesPass::MapCitiesPass(id<MTLLibrary> library)
    : pipeline_(MapPictures::make_pipeline(library, @"map_cities_vertex", @"map_cities_fragment",
                                           MapPictures::Laying::OverOthers)) {}

void MapCitiesPass::encode(id<MTLRenderCommandEncoder> encoder, const CityMap& cities,
                           const VWMapSheet& sheet, const wire::WorldPosition& middle,
                           float pixels) const {
    const auto first = cities.first();
    const auto corner =
        offset_between(middle, wire::WorldPosition{first.x, first.z, wire::Vec3{0, 0, 0}});
    VWMapCities shape{.corner = {corner.x(), corner.z()},
                      .metres = kSectorSizeMetres,
                      .pixel = sheet.metres / pixels};
    std::ranges::transform(cities.looks(), std::begin(shape.looks),
                           [](CityLook look) { return static_cast<unsigned char>(look); });
    [encoder setRenderPipelineState:pipeline_];
    [encoder setVertexBytes:&sheet length:sizeof(sheet) atIndex:VWMapBufferIndexSheet];
    [encoder setVertexBytes:&shape length:sizeof(shape) atIndex:VWMapBufferIndexArea];
    [encoder setFragmentBytes:&shape length:sizeof(shape) atIndex:VWMapBufferIndexArea];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
}

}  // namespace vw::client
