#include <VWClientCore/Hud/HudSpots.hpp>
#include <VWClientCore/Waypoints/WaypointChoice.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

constexpr auto kDegree = HudSpots::kDegree;

class WaypointChoiceTest : public testing::Test {
protected:
    static WaypointSight at(std::uint64_t number, float metres, float yaw_degrees,
                            WaypointKind kind = WaypointKind::Land) {
        return {.id = {kind, number}, .metres = metres, .reach_metres = 50.0F, .yaw = yaw_degrees * kDegree,
                .half_across = 5 * kDegree};
    }

    /// The numbers of those with a sign.
    std::vector<std::uint64_t> chosen(const std::vector<WaypointSight>& sights) {
        std::vector<std::uint64_t> numbers;
        for (const auto& sign : choice_.choose(sights, goal_)) {
            numbers.push_back(sights[sign.sight].id.number);
        }
        return numbers;
    }

    /// How high the signs hang, the goal first and then the nearest.
    std::vector<int> levels(const std::vector<WaypointSight>& sights) {
        std::vector<int> levels;
        for (const auto& sign : choice_.choose(sights, goal_)) {
            levels.push_back(sign.level);
        }
        return levels;
    }

    WaypointChoice choice_;
    std::optional<Waypoint::Id> goal_;
};

using Numbers = std::vector<std::uint64_t>;

TEST_F(WaypointChoiceTest, TakesTheNearestFirstAndTheGoalBeforeAll) {
    const std::vector sights{at(1, 900, 0), at(2, 300, 40), at(3, 5'000, 80)};
    EXPECT_EQ(chosen(sights), (Numbers{2, 1, 3}));
    goal_ = sights[2].id;
    EXPECT_EQ(chosen(sights), (Numbers{3, 2, 1}));
}

TEST_F(WaypointChoiceTest, LeavesRoomForOtherKinds) {
    std::vector<WaypointSight> sights;
    for (std::uint64_t number = 1; number <= 5'000; ++number) {
        sights.push_back(at(number, 100.0F + static_cast<float>(number), static_cast<float>(number % 18) * 20.0F));
    }
    sights.push_back(at(9'001, 9'000, 250, WaypointKind::Friend));
    sights.push_back(at(9'002, 9'500, 310, WaypointKind::Start));
    EXPECT_EQ(chosen(sights), (Numbers{1, 2, 3, 4, 5, 6, 9'001, 9'002}));
}

TEST_F(WaypointChoiceTest, NeverShowsMoreThanTheMost) {
    std::vector<WaypointSight> sights;
    for (std::uint64_t number = 0; number < 18; ++number) {
        sights.push_back(at(number, 100.0F + static_cast<float>(number), static_cast<float>(number) * 20.0F,
                            static_cast<WaypointKind>(number % 6)));
    }
    EXPECT_EQ(chosen(sights).size(), WaypointChoice::kMostSigns);
}

TEST_F(WaypointChoiceTest, PutsThoseInTheSameDirectionIntoOneSign) {
    const std::vector sights{at(1, 400, 178), at(2, 500, -179), at(3, 600, 100)};
    const std::vector<WaypointChoice::Sign> expected{{.sight = 0, .others = {1}}, {.sight = 2}};
    EXPECT_EQ(choice_.choose(sights, goal_), expected);
}

TEST_F(WaypointChoiceTest, KeepsThemTogetherUntilTheyAreClearlyApart) {
    EXPECT_EQ(chosen({at(1, 400, 0), at(2, 500, 4.5F)}).size(), 2U);
    EXPECT_EQ(chosen({at(1, 400, 0), at(2, 500, 3.5F)}).size(), 1U);
    EXPECT_EQ(chosen({at(1, 400, 0), at(2, 500, 4.5F)}).size(), 1U);
    EXPECT_EQ(chosen({at(1, 400, 0), at(2, 500, 5)}).size(), 2U);
}

TEST_F(WaypointChoiceTest, HangsNeighboursAboveEachOther) {
    const std::vector sights{at(1, 400, 0), at(2, 500, 8), at(3, 600, -8), at(4, 700, 16), at(5, 800, 40)};
    EXPECT_EQ(levels(sights), (std::vector{0, 1, 1, 0, 0})) << "as low as there is room";
    goal_ = sights[0].id;
    EXPECT_EQ(levels(sights), (std::vector{0, 1, 1, 0, 0})) << "also above the larger one of a goal";
}

TEST_F(WaypointChoiceTest, ComesDownOnlyWhereItCanStay) {
    EXPECT_EQ(levels({at(1, 400, 0), at(2, 500, 13)}), (std::vector{0, 0}));
    EXPECT_EQ(levels({at(1, 400, 0), at(2, 500, 12)}), (std::vector{0, 1}));
    EXPECT_EQ(levels({at(1, 400, 0), at(2, 500, 13)}), (std::vector{0, 1}));
    EXPECT_EQ(levels({at(1, 400, 0), at(2, 500, 15.5F)}), (std::vector{0, 0}));
}

TEST_F(WaypointChoiceTest, SharesASignWhereAllLevelsAreTaken) {
    std::vector<WaypointSight> sights;
    for (std::uint64_t number = 0; number < 5; ++number) {
        const auto count = static_cast<float>(number);
        sights.push_back(at(number, 400.0F + count, count * 4.1F));
        sights.back().half_across = 8 * kDegree;
    }
    const std::vector<WaypointChoice::Sign> expected{
        {.sight = 0}, {.sight = 1, .level = 1}, {.sight = 2, .level = 2}, {.sight = 3, .level = 3, .others = {4}}};
    EXPECT_EQ(choice_.choose(sights, goal_), expected);
}

TEST_F(WaypointChoiceTest, KeepsItsNameWhileTwoAreAboutAsFar) {
    EXPECT_EQ(chosen({at(1, 400, 0), at(2, 410, 3)}), Numbers{1});
    EXPECT_EQ(chosen({at(1, 400, 0), at(2, 390, 3)}), Numbers{1});
    EXPECT_EQ(chosen({at(1, 400, 0), at(2, 300, 3)}), Numbers{2});
}

TEST_F(WaypointChoiceTest, GoesOnArrivalAndComesBackFurtherAway) {
    EXPECT_EQ(chosen({at(1, 55, 0)}), Numbers{1});
    EXPECT_EQ(chosen({at(1, 49, 0)}), Numbers{});
    EXPECT_EQ(chosen({at(1, 55, 0)}), Numbers{});
    EXPECT_EQ(chosen({at(1, 70, 0)}), Numbers{1});
}

}  // namespace
}  // namespace vw::client
