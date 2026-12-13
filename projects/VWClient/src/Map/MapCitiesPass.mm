#include <VWClient/Map/MapCitiesPass.hpp>

#include <VWClient/Map/MapPictures.hpp>
#include <VWClientCore/World/Scene.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <algorithm>
#include <cmath>
#include <span>
#include <vector>

namespace vw::client {
namespace {

static_assert(VWMapCityPartlyFree == static_cast<int>(CityLook::PartlyFree) &&
              VWMapCityTaken == static_cast<int>(CityLook::Taken) &&
              VWMapCityOwn == static_cast<int>(CityLook::Own) &&
              VWMapCityForAll == static_cast<int>(CityLook::KeptForAll));

/// Metal takes no more bytes at once without a buffer.
constexpr std::size_t kMostAtOnce = 4096 / sizeof(VWMapCity);

}  // namespace

MapCitiesPass::MapCitiesPass(id<MTLLibrary> library)
    : pipeline_(MapPictures::make_pipeline(library, @"map_cities_vertex", @"map_cities_fragment",
                                           MapPictures::Laying::OverOthers)) {}

void MapCitiesPass::encode(id<MTLRenderCommandEncoder> encoder, const CityMap& cities,
                           const VWMapSheet& sheet, const wire::WorldPosition& middle,
                           float pixels) const {
    const Scene scene{middle};
    std::vector<VWMapCity> shapes;
    for (const auto& city : cities.cities) {
        const things::CityFrame frame{city.place};
        const auto on_map = [&](float x, float z) {
            const auto place = scene.from(frame.on_ground(x, z));
            return simd_float2{place.x(), place.z()};
        };
        constexpr auto kSide = static_cast<float>(land::CityPlace::kSizeMetres);
        const auto corner = on_map(0.0F, 0.0F);
        const auto centre = on_map(kSide / 2, kSide / 2);
        if (std::max(std::abs(centre.x), std::abs(centre.y)) < sheet.metres / 2 + kSide) {
            shapes.push_back({.corner = corner,
                              .along_x = on_map(kSide, 0.0F) - corner,
                              .along_z = on_map(0.0F, kSide) - corner,
                              .pixels = kSide * pixels / sheet.metres,
                              .look = static_cast<unsigned int>(city.look)});
        }
    }
    [encoder setRenderPipelineState:pipeline_];
    [encoder setVertexBytes:&sheet length:sizeof(sheet) atIndex:VWMapBufferIndexSheet];
    for (std::span<const VWMapCity> left{shapes}; !left.empty();) {
        const auto some = left.first(std::min(left.size(), kMostAtOnce));
        [encoder setVertexBytes:some.data() length:some.size_bytes() atIndex:VWMapBufferIndexArea];
        [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip
                    vertexStart:0
                    vertexCount:4
                  instanceCount:some.size()];
        left = left.subspan(some.size());
    }
}

}  // namespace vw::client
