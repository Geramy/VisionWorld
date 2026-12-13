#include <VWServer/Travel/OpenView.hpp>

#include <VWServer/World/SessionTable.hpp>
#include <VWServer/World/WorldRules.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <vector>

namespace vw::server {
namespace {

class OpenViewTest : public testing::Test {
protected:
    PlayerSession& join(std::uint32_t peer, float x, float z) {
        return sessions_.join(PeerId{peer}, "p", moved_by(rules_.spawn, {x, 0, z}), {});
    }
    /// The cosine between where `who` should look and where (x, z) is.
    float towards(const PlayerSession& who, float x, float z) const {
        const auto yaw = OpenView{land_, sessions_.crowd()}.from(who);
        return (-std::sin(yaw) * x - std::cos(yaw) * z) / std::hypot(x, z);
    }

    WorldRules rules_;
    LandStore land_{nature::LandGenerator{rules_.land_seed, rules_.spawn}};
    SessionTable sessions_;
};

TEST_F(OpenViewTest, DoesNotLookAtAWall) {
    const auto& ada = join(1, 0, 0);
    const auto free_yaw = OpenView{land_, sessions_.crowd()}.from(ada);
    const auto x = -20.0F * std::sin(free_yaw);
    const auto z = -20.0F * std::cos(free_yaw);
    land_.reshape(TerrainChunkId::containing(moved_by(ada.avatar().position(), {x, 0, z})),
                  std::vector<std::int32_t>(TerrainChunk::kSampleCount, 5'000));
    EXPECT_LT(towards(ada, x, z), 0.95F);
}

TEST_F(OpenViewTest, DoesNotLookIntoABack) {
    const auto& ada = join(1, 0, 0);
    const auto free_yaw = OpenView{land_, sessions_.crowd()}.from(ada);
    const auto x = -1.5F * std::sin(free_yaw);
    const auto z = -1.5F * std::cos(free_yaw);
    EXPECT_GT(towards(ada, x, z), 0.99F);
    join(2, x, z);
    EXPECT_LT(towards(ada, x, z), 0.9F);
}

}  // namespace
}  // namespace vw::server
