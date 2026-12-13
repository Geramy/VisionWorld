#pragma once

#include <VWClient/Land/DrawnLand.hpp>
#include <VWClient/Land/FarLandMaker.hpp>
#include <VWClient/Net/WorldConnection.hpp>
#include <VWClientCore/Threads/LatestValue.hpp>

#include <array>
#include <map>
#include <memory>
#include <thread>

namespace vw::client {

/// Prepares arriving land for drawing on a thread of its own, so no frame waits.
class LandLoader {
public:
    /// `connection` must outlive the loader.
    LandLoader(id<MTLDevice> device, WorldConnection& connection);

    /// For the drawing thread. Null when there is nothing new.
    [[nodiscard]] const std::shared_ptr<const DrawnLand>* take() { return ready_.take(); }

    /// The same for the land further away.
    [[nodiscard]] const std::shared_ptr<const FarLand>* take_far() { return far_ready_.take(); }

private:
    /// A chunk and the four around it, which its light depends on.
    using Sources = std::array<std::shared_ptr<const TerrainChunk>, 5>;
    struct Made {
        Sources sources;
        std::shared_ptr<const LandPatch> patch;
    };

    void run(const std::stop_token& stop);
    [[nodiscard]] std::shared_ptr<const DrawnLand> prepare(const LandSnapshot& land);
    [[nodiscard]] std::shared_ptr<const LandPatch> make_patch(const TerrainChunk& chunk,
                                                              const TerrainMap& land) const;

    id<MTLDevice> device_;
    WorldConnection& connection_;
    LatestValue<std::shared_ptr<const DrawnLand>> ready_;
    LatestValue<std::shared_ptr<const FarLand>> far_ready_;
    /// Only the loader's thread uses these.
    std::map<TerrainChunkId, Made> made_;
    FarLandMaker far_maker_;

    /// Last, so it stops before the rest goes away.
    std::jthread thread_;
};

}  // namespace vw::client
