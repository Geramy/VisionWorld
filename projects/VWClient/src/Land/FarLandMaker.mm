#include <VWClient/Land/FarLandMaker.hpp>

#include <VWClient/Render/ShaderTypes.h>
#include <VWClient/Render/Upload.hpp>
#include <VWClientCore/Land/WaterMesh.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace vw::client {

std::shared_ptr<const FarLand> FarLandMaker::make(const LandSurvey::Tiles& tiles) {
    auto land = std::make_shared<FarLand>();
    for (const auto& [id, tile] : tiles) {
        const auto before = made_->patches.find(id);
        const bool is_same =
            before != made_->patches.end() && before->second->version == tile->version();
        land->patches.emplace(id, is_same ? before->second : make_patch(*tile));
    }
    made_ = land;
    return land;
}

id<MTLTexture> FarLandMaker::make_ground(const OverviewTile& tile, const FarMesh::Reach& reach) const {
    constexpr NSUInteger kSide = FarMesh::kPointsPerSide;
    constexpr auto kMost = 65'535.0F;
    const auto part = [](float share) {
        return static_cast<std::uint16_t>(std::lround(std::clamp(share, 0.0F, 1.0F) * kMost));
    };
    const auto rise = [&](float metres) { return part(0.5F + 0.5F * metres / VW_FAR_MOST_RISE); };
    std::vector<std::array<std::uint16_t, 4>> points;
    points.reserve(kSide * kSide);
    for (const auto& point : FarMesh::points(tile)) {
        points.push_back({part((point.height - reach.lowest) / FarLandMaker::height_of(reach)), rise(point.rise_x),
                          rise(point.rise_z), 0});
    }
    MTLTextureDescriptor* descriptor = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA16Unorm
                                                                                          width:kSide
                                                                                         height:kSide
                                                                                      mipmapped:NO];
    descriptor.usage = MTLTextureUsageShaderRead;
    descriptor.storageMode = MTLStorageModeShared;
    id<MTLTexture> ground = [device_ newTextureWithDescriptor:descriptor];
    ground.label = @"Far land: ground";
    [ground replaceRegion:MTLRegionMake2D(0, 0, kSide, kSide)
              mipmapLevel:0
                withBytes:points.data()
              bytesPerRow:kSide * sizeof(points.front())];
    return ground;
}

std::shared_ptr<const FarPatch> FarLandMaker::make_patch(const OverviewTile& tile) const {
    const WaterMesh water{tile};
    const auto blocks = FarMesh::reaches(tile);
    const FarMesh::Reach whole{std::ranges::min(blocks, {}, &FarMesh::Reach::lowest).lowest,
                               std::ranges::max(blocks, {}, &FarMesh::Reach::highest).highest};
    return std::make_shared<const FarPatch>(
        FarPatch{tile.version(), make_ground(tile, whole), blocks, whole, FarDetail::of(tile),
                 upload(device_, water.points(), @"Far land: water"), water.starts()});
}

}  // namespace vw::client
