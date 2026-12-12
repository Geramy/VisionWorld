#pragma once

#include <VWSchemas/common/Space_generated.h>
#include <VWServer/Land/LandNoise.hpp>
#include <VWShared/Terrain/TerrainChunk.hpp>

#include <cstdint>

namespace vw::server {

/// Makes the land nobody has changed yet: a flat hill to start on, ridges to the
/// north and the sea to the east. The same seed always gives the same land.
class LandGenerator {
public:
    static constexpr std::uint32_t kFirstVersion = 1;

    /// `start` is the middle of the hill, where the land has height 0.
    LandGenerator(std::uint64_t seed, const wire::WorldPosition& start);

    [[nodiscard]] TerrainChunk generate(const TerrainChunkId& id) const;

private:
    /// Metres, for a place in metres from the start.
    [[nodiscard]] double height_at(double x, double z) const;
    [[nodiscard]] double rolling_hills(double x, double z) const;
    [[nodiscard]] double mountains(double x, double z) const;

    LandNoise noise_;
    double start_x_;
    double start_z_;
};

}  // namespace vw::server
