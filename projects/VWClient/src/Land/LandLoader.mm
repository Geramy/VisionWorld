#include <VWClient/Land/LandLoader.hpp>

#include <VWClient/Render/ShaderTypes.h>
#include <VWClient/Render/Upload.hpp>
#include <VWClientCore/Land/BareRock.hpp>
#include <VWClientCore/Land/LandMesh.hpp>
#include <VWClientCore/Land/WaterMesh.hpp>

#include <algorithm>
#include <chrono>
#include <utility>

namespace vw::client {
namespace {

constexpr std::chrono::milliseconds kPause{30};

static_assert(sizeof(LandVertex) == sizeof(VWLandVertex) &&
              offsetof(LandVertex, height) == offsetof(VWLandVertex, height) &&
              offsetof(LandVertex, rise_x) == offsetof(VWLandVertex, rise_x) &&
              offsetof(LandVertex, rise_z) == offsetof(VWLandVertex, rise_z));

}  // namespace

LandLoader::LandLoader(id<MTLDevice> device, WorldConnection& connection, HomeLand home)
    : device_(device),
      connection_(connection),
      far_maker_(device),
      home_(std::move(home)),
      thread_([this](const std::stop_token& stop) { run(stop); }) {}

void LandLoader::run(const std::stop_token& stop) {
    while (!stop.stop_requested()) {
        bool is_busy = false;
        @autoreleasepool {
            take_from_server();
            is_busy = make_own();
        }
        if (!is_busy) {
            std::this_thread::sleep_for(kPause);
        }
    }
}

void LandLoader::take_from_server() {
    if (const auto* land = connection_.take_land()) {
        home_.reset();
        ready_.publish(prepare(*land));
    }
    if (const auto* tiles = connection_.take_far_land()) {
        home_.reset();
        std::erase_if(own_tiles_, [&](const auto& own) { return tiles->contains(own.first); });
        show_far(*tiles);
    }
}

bool LandLoader::make_own() {
    if (!home_) {
        return false;
    }
    if (const auto* here = places_.take()) {
        home_->stand_at(*here);
    }
    const bool is_busy = home_->step();
    if (const auto land = home_->take_land()) {
        ready_.publish(prepare(*land));
    }
    if (auto tiles = home_->take_tiles()) {
        own_tiles_ = *std::move(tiles);
        show_far({});
        overviews_.publish(own_tiles_);
    }
    return is_busy;
}

/// The app's own tiles stay until the server's are there, so that the mountains do not
/// disappear meanwhile.
void LandLoader::show_far(const LandSurvey::Tiles& arrived) {
    auto tiles = arrived;
    tiles.insert(own_tiles_.begin(), own_tiles_.end());
    far_ready_.publish(far_maker_.make(tiles));
}

std::shared_ptr<const DrawnLand> LandLoader::prepare(const LandSnapshot& land) {
    auto drawn = std::make_shared<DrawnLand>();
    std::map<globe::PieceId, Made> made;
    for (const auto& [id, chunk] : land.chunks) {
        const auto beside = id.neighbours();
        Sources sources{chunk, land.chunks.find(beside[0]), land.chunks.find(beside[1]),
                        land.chunks.find(beside[2]), land.chunks.find(beside[3])};
        const auto before = made_.find(id);
        const bool is_same = before != made_.end() && before->second.sources == sources;
        auto patch = is_same ? before->second.patch : make_patch(*chunk, land.chunks);
        drawn->patches.emplace(id, patch);
        made.emplace(id, Made{std::move(sources), std::move(patch)});
    }
    made_ = std::move(made);
    drawn->land = land;
    return drawn;
}

std::shared_ptr<const LandPatch> LandLoader::make_patch(const TerrainChunk& chunk,
                                                        const TerrainMap& land) const {
    const auto points = LandMesh::points(chunk, land);
    const WaterMesh water{chunk};
    const auto [lowest, highest] = std::ranges::minmax(points, {}, &LandVertex::height);
    return std::make_shared<const LandPatch>(
        LandPatch{upload(device_, points, @"Land: points"), lowest.height, highest.height,
                  upload(device_, water.points(), @"Land: water"), water.points().size(),
                  BareRock::may_show(points, kSeaLevelMetres)});
}

}  // namespace vw::client
