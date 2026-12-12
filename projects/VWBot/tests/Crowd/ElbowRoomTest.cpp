#include <VWBot/Crowd/ElbowRoom.hpp>
#include <VWBot/Crowd/Gait.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>

namespace vw::bot {
namespace {

constexpr float kStep = 1.0F / 30.0F;
const wire::Vec3 kEast{1.4F, 0.0F, 0.0F};
const wire::Vec3 kStill{0.0F, 0.0F, 0.0F};

/// Where a bot ends that wants to go east, and how near it came to the other.
struct Passing {
    float x = 0.0F;
    float nearest = 100.0F;
    int changes_of_side = 0;
};

/// Walks east for 10 s towards someone at `meets` who walks at `theirs` and sways a little,
/// so that now one side is the shorter way and now the other.
Passing pass(const wire::Vec3& meets, const wire::Vec3& theirs) {
    ElbowRoom room;
    Gait gait;
    Passing result;
    float z = 0.0F;
    auto side = 0.0F;
    for (int i = 0; i < 300; ++i) {
        const auto seconds = static_cast<float>(i) * kStep;
        const auto sway = i % 2 == 0 ? 0.05F : -0.05F;
        std::array others{ElbowRoom::Other{{meets.x() + theirs.x() * seconds - result.x, 0.0F,
                                            meets.z() + theirs.z() * seconds + sway - z},
                                           theirs}};
        const auto way = room.around(kEast, gait.velocity(), others);
        if (way.z() * side < 0.0F) {
            ++result.changes_of_side;
        }
        side = way.z() != 0.0F ? way.z() : side;
        const auto step = gait.towards(way, kStep);
        result.x += step.x();
        z += step.z();
        result.nearest = std::min(result.nearest, std::hypot(others[0].place.x(), others[0].place.z()));
    }
    return result;
}

TEST(ElbowRoomTest, NobodyInTheWayChangesNothing) {
    std::array others{ElbowRoom::Other{{6.0F, 0.0F, 0.0F}, kStill},
                      ElbowRoom::Other{{0.0F, 0.0F, -2.0F}, kStill},
                      ElbowRoom::Other{{3.0F, 0.0F, 0.0F}, {3.0F, 0.0F, 0.0F}}};
    const auto way = ElbowRoom{}.around(kEast, kEast, others);
    EXPECT_EQ(way.x(), kEast.x());
    EXPECT_EQ(way.z(), kEast.z());
}

TEST(ElbowRoomTest, PassesSomeoneWhoStandsOnOneSide) {
    const auto result = pass({6.0F, 0.0F, 0.0F}, kStill);
    EXPECT_GT(result.x, 11.0F) << "it must get past without much delay";
    EXPECT_GT(result.nearest, 1.1F);
    EXPECT_EQ(result.changes_of_side, 0);
}

TEST(ElbowRoomTest, PassesSomeoneWhoComesTowardsIt) {
    const auto result = pass({12.0F, 0.0F, 0.1F}, {-1.4F, 0.0F, 0.0F});
    EXPECT_GT(result.x, 11.0F);
    EXPECT_GT(result.nearest, 1.1F);
    EXPECT_EQ(result.changes_of_side, 0);
}

TEST(ElbowRoomTest, MayLeaveSomeoneWhoIsTooNear) {
    std::array others{ElbowRoom::Other{{-0.3F, 0.0F, 0.0F}, kStill}};
    EXPECT_EQ(ElbowRoom{}.around(kEast, kStill, others).x(), kEast.x());
}

TEST(ElbowRoomTest, WaitsWhenHemmedIn) {
    std::array<ElbowRoom::Other, 8> others;
    for (std::size_t i = 0; i < others.size(); ++i) {
        const auto angle = static_cast<float>(i) * std::numbers::pi_v<float> / 4.0F;
        others[i] = {{1.25F * std::cos(angle), 0.0F, 1.25F * std::sin(angle)}, kStill};
    }
    const auto way = ElbowRoom{}.around(kEast, kStill, others);
    EXPECT_EQ(std::hypot(way.x(), way.z()), 0.0F);
}

}  // namespace
}  // namespace vw::bot
