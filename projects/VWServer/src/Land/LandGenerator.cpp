#include <VWServer/Land/LandGenerator.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <cmath>

namespace vw::server {
namespace {

double smooth_step(double from, double to, double value) {
    const auto t = std::clamp((value - from) / (to - from), 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

/// The land falls away to the east, into the sea.
double coast(double x) {
    return -32.0 * smooth_step(30.0, 190.0, x);
}

double metres_from_origin(std::int32_t sector, float local) {
    return static_cast<double>(sector) * kSectorSizeMetres + static_cast<double>(local);
}

}  // namespace

LandGenerator::LandGenerator(std::uint64_t seed, const wire::WorldPosition& start)
    : noise_(seed),
      start_x_(metres_from_origin(start.sector_x(), start.local().x())),
      start_z_(metres_from_origin(start.sector_z(), start.local().z())) {}

TerrainChunk LandGenerator::generate(const TerrainChunkId& id) const {
    return {id, kFirstVersion, sample(id.corner(), 1.0, 100.0)};
}

OverviewTile LandGenerator::generate(const OverviewTileId& id) const {
    return {id, kFirstVersion,
            sample(id.corner(), static_cast<double>(id.step_metres()),
                   1.0 / static_cast<double>(OverviewTile::height_unit(id.level)))};
}

std::vector<std::int32_t> LandGenerator::sample(const wire::WorldPosition& corner,
                                                double metres_apart,
                                                double steps_per_metre) const {
    const auto corner_x = metres_from_origin(corner.sector_x(), corner.local().x()) - start_x_;
    const auto corner_z = metres_from_origin(corner.sector_z(), corner.local().z()) - start_z_;
    std::vector<std::int32_t> heights;
    heights.reserve(TerrainChunk::kSampleCount);
    for (std::size_t z = 0; z < TerrainChunk::kSamplesPerSide; ++z) {
        for (std::size_t x = 0; x < TerrainChunk::kSamplesPerSide; ++x) {
            const auto metres = height_at(corner_x + static_cast<double>(x) * metres_apart,
                                          corner_z + static_cast<double>(z) * metres_apart);
            heights.push_back(static_cast<std::int32_t>(std::lround(metres * steps_per_metre)));
        }
    }
    return heights;
}

float LandGenerator::ground_at(const TerrainChunkId& id, float x, float z) const {
    const auto corner = id.corner();
    const auto corner_x = metres_from_origin(corner.sector_x(), corner.local().x()) - start_x_;
    const auto corner_z = metres_from_origin(corner.sector_z(), corner.local().z()) - start_z_;
    return TerrainChunk::height_between(x, z, [&](std::size_t column, std::size_t row) {
        const auto metres = height_at(corner_x + static_cast<double>(column),
                                      corner_z + static_cast<double>(row));
        return static_cast<float>(std::lround(metres * 100.0)) / 100.0F;
    });
}

double LandGenerator::height_at(double x, double z) const {
    constexpr auto kDropFromTheStartingHill = -9.0;
    const auto landscape =
        kDropFromTheStartingHill + rolling_hills(x, z) + mountains(x, z) + coast(x);
    return landscape * smooth_step(5.0, 60.0, std::hypot(x, z));
}

double LandGenerator::rolling_hills(double x, double z) const {
    return 14.0 * (noise_.at(x * 0.012, z * 0.012, 0) - 0.5) +
           5.0 * (noise_.at(x * 0.035, z * 0.035, 1) - 0.5);
}

/// Folding noise around its middle makes ridges; each finer layer roughens them.
double LandGenerator::mountains(double x, double z) const {
    const auto share = smooth_step(-130.0, -400.0, z);
    if (share == 0.0) {
        return 0.0;
    }
    auto height = 0.0;
    auto strength = 120.0;
    auto frequency = 0.0065;
    for (std::uint64_t layer = 2; layer < 6; ++layer) {
        const auto ridge =
            1.0 - std::abs(2.0 * noise_.at(x * frequency, z * frequency, layer) - 1.0);
        height += strength * ridge * ridge;
        strength *= 0.42;
        frequency *= 2.1;
    }
    return height * share;
}

}  // namespace vw::server
