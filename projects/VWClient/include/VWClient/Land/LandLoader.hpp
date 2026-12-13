#pragma once

#include <VWClient/Land/DrawnLand.hpp>
#include <VWClient/Land/FarLandMaker.hpp>
#include <VWClient/Land/WorldGround.hpp>
#include <VWClient/Net/WorldConnection.hpp>
#include <VWClientCore/Land/HomeLand.hpp>
#include <VWClientCore/Threads/LatestValue.hpp>

#include <array>
#include <map>
#include <memory>
#include <optional>
#include <thread>

namespace vw::client {

/// Prepares land for drawing on a thread of its own, so no frame waits: what arrives from
/// the server, and until then the app's own.
class LandLoader {
public:
    /// `connection` must outlive the loader.
    LandLoader(id<MTLDevice> device, WorldConnection& connection, HomeLand home);

    /// Where the player is, for the app's own land. From the drawing thread.
    void stand_at(const wire::WorldPosition& here) { places_.publish(here); }

    /// Offers what is new. From the drawing thread.
    void hand_to(WorldGround& ground) {
        if (const auto* land = ready_.take()) {
            ground.offer(*land);
        }
        if (const auto* far = far_ready_.take()) {
            ground.offer(*far);
        }
    }

    /// For the drawing thread too. What the large map shows while no server tells. Null when there is nothing new.
    [[nodiscard]] const LandSurvey::Tiles* take_overview() { return overviews_.take(); }

private:
    /// A chunk and the four around it, which its light depends on.
    using Sources = std::array<std::shared_ptr<const TerrainChunk>, 5>;
    struct Made {
        Sources sources;
        std::shared_ptr<const LandPatch> patch;
    };

    void run(const std::stop_token& stop);
    void take_from_server();
    /// False when there is nothing to do now.
    bool make_own();
    void show_far(const LandSurvey::Tiles& arrived);
    [[nodiscard]] std::shared_ptr<const DrawnLand> prepare(const LandSnapshot& land);
    [[nodiscard]] std::shared_ptr<const LandPatch> make_patch(const TerrainChunk& chunk,
                                                              const TerrainMap& land) const;

    id<MTLDevice> device_;
    WorldConnection& connection_;
    LatestValue<std::shared_ptr<const DrawnLand>> ready_;
    LatestValue<std::shared_ptr<const FarLand>> far_ready_;
    LatestValue<LandSurvey::Tiles> overviews_;
    LatestValue<wire::WorldPosition> places_;
    /// Only the loader's thread uses these.
    std::map<TerrainChunkId, Made> made_;
    FarLandMaker far_maker_;
    /// Empty once the server has sent land.
    std::optional<HomeLand> home_;
    /// Tiles of the app's own that the server has not sent yet.
    LandSurvey::Tiles own_tiles_;

    /// Last, so it stops before the rest goes away.
    std::jthread thread_;
};

}  // namespace vw::client
