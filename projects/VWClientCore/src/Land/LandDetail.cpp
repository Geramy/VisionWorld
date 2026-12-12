#include <VWClientCore/Land/LandDetail.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {

float LandDetail::distance_to_chunk(float x, float z) {
    constexpr auto kSize = static_cast<float>(TerrainChunkId::kSizeMetres);
    return std::hypot(x - std::clamp(x, 0.0F, kSize), z - std::clamp(z, 0.0F, kSize));
}

}  // namespace vw::client
