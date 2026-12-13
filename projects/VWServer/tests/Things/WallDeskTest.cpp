#include "BuildingTown.hpp"

namespace vw::server {
namespace {

using namespace things;

using WallDeskTest = BuildingTown;

TEST_F(WallDeskTest, AWallStopsWhoeverKnowsItAndCannotMoveIt) {
    rules_.building.time_to_hear = std::chrono::seconds{0};
    open();
    for (const auto peer : {kAnn, kBob}) {
        ASSERT_TRUE(enter(peer));
        stand(peer, ground_at(kCity.x, kCity.z, 300, 300));
    }
    step();
    auto pose = standing_at(305, 300);
    pose.place.y += static_cast<std::int32_t>(1.0F * ThingPlace::kStepsPerMetre);
    place(kAnn, pose, {.size = {200, 3'000, 30'000}});
    std::uint32_t moves = 0;
    const auto passes = [&](PeerId peer) {
        stand(peer, ground_at(kCity.x, kCity.z, 304, 300));
        auto& who = *sessions_.find(peer);
        const wire::Move move{++moves, 0, ground_at(kCity.x, kCity.z, 306, 300), {}, 0.0F};
        return desk_->may_be(who, move, ground_, now_ + std::chrono::milliseconds{33});
    };
    EXPECT_FALSE(passes(kBob));
    EXPECT_TRUE(passes(kAnn)) << "she may carry it away";
    carry_out(land::HideThings{person(kAnn), true});
    EXPECT_TRUE(passes(kBob)) << "he does not see it";
    carry_out(land::HideThings{person(kAnn), false});
    EXPECT_FALSE(passes(kBob));
    ASSERT_TRUE(enter(kCat));
    EXPECT_TRUE(passes(kCat)) << "she was not told about it yet";
}

}  // namespace
}  // namespace vw::server
