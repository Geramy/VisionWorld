#include <VWClient/Land/LandLoader.hpp>

#include <VWClient/Render/ShaderTypes.h>
#include <VWClient/Render/Upload.hpp>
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

LandLoader::LandLoader(id<MTLDevice> device, WorldConnection& connection)
    : device_(device),
      connection_(connection),
      far_maker_(device),
      thread_([this](const std::stop_token& stop) { run(stop); }) {}

void LandLoader::run(const std::stop_token& stop) {
    while (!stop.stop_requested()) {
        @autoreleasepool {
            if (const auto* land = connection_.take_land()) {
                ready_.publish(prepare(*land));
            }
            if (const auto* tiles = connection_.take_far_land()) {
                far_ready_.publish(far_maker_.make(*tiles));
            }
        }
        std::this_thread::sleep_for(kPause);
    }
}

std::shared_ptr<const DrawnLand> LandLoader::prepare(const LandSnapshot& land) {
    auto drawn = std::make_shared<DrawnLand>();
    std::map<TerrainChunkId, Made> made;
    for (const auto& [id, chunk] : land.chunks) {
        Sources sources{chunk, land.chunks.find({id.x - 1, id.z}), land.chunks.find({id.x + 1, id.z}),
                        land.chunks.find({id.x, id.z - 1}), land.chunks.find({id.x, id.z + 1})};
        const auto before = made_.find(id);
        const bool is_same = before != made_.end() && before->second.sources == sources;
        auto patch = is_same ? before->second.patch : make_patch(*chunk, land.chunks);
        drawn->patches.emplace(id, patch);
        made.emplace(id, Made{std::move(sources), std::move(patch)});
    }
    made_ = std::move(made);
    drawn->ground = LandGround{land};
    return drawn;
}

std::shared_ptr<const LandPatch> LandLoader::make_patch(const TerrainChunk& chunk,
                                                        const TerrainMap& land) const {
    const auto points = LandMesh::points(chunk, land);
    const WaterMesh water{chunk};
    const auto [lowest, highest] = std::ranges::minmax(points, {}, &LandVertex::height);
    return std::make_shared<const LandPatch>(
        LandPatch{upload(device_, points), lowest.height, highest.height,
                  upload(device_, water.points()), water.points().size()});
}

}  // namespace vw::client
