#include <VWClientCore/Land/LandSnapshot.hpp>

#include <VWShared/Core/WorldPosition.hpp>

namespace vw::client {

bool LandSnapshot::reaches(float x, float z, float metres) const {
    const auto first = TerrainChunkId::containing(moved_by(origin, {x - metres, 0, z - metres}));
    const auto last = TerrainChunkId::containing(moved_by(origin, {x + metres, 0, z + metres}));
    for (auto id = first; id.z <= last.z; ++id.z) {
        for (id.x = first.x; id.x <= last.x; ++id.x) {
            if (!chunks.find(id)) {
                return false;
            }
        }
    }
    return true;
}

}  // namespace vw::client
