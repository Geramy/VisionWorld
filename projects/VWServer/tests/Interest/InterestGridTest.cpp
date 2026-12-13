#include <VWServer/Interest/InterestGrid.hpp>
#include <VWShared/Land/CityGrid.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <random>
#include <set>

namespace vw::server {
namespace {

class InterestGridTest : public testing::Test {
protected:
    void join(std::uint64_t player, const wire::WorldPosition& place) {
        sessions_.join(PeerId{player}, "p", place, {});
    }

    SessionTable sessions_;
};

TEST_F(InterestGridTest, FindsEverybodyInViewWhereverOnThePlanet) {
    constexpr auto kView = 64.0F;
    std::mt19937 dice{1};
    std::uniform_real_distribution<float> metres{-150.0F, 150.0F};
    std::uint64_t player = 0;
    for (const auto& direction : {globe::Vector{0, 1, 0}, globe::Vector{0, -1, 0}, globe::Vector{0, 0, 1},
                                  globe::Vector{0.5, 0.5, -0.5}.normalized()}) {
        const auto middle = position_of(globe::Place::above(direction, 3.0));
        for (int i = 0; i < 150; ++i) {
            join(++player, moved_by(middle, {metres(dice), metres(dice) / 5.0F, metres(dice)}));
        }
    }
    InterestGrid grid{kView};
    grid.rebuild(sessions_);
    for (const auto& [peer, viewer] : sessions_) {
        const auto& here = viewer.avatar().position();
        const auto near = grid.around(InterestCell::containing(here), 1'000);
        const std::set<const PlayerSession*> found{near.begin(), near.end()};
        EXPECT_EQ(found.size(), near.size()) << "each once";
        for (const auto& [other_peer, other] : sessions_) {
            if (metres_between(here, other.avatar().position()) <= kView) {
                EXPECT_TRUE(found.contains(&other));
            }
        }
        EXPECT_LE(near.size(), 150U) << "nobody from elsewhere on the planet";
    }
}

TEST_F(InterestGridTest, TheNearestCellsComeFirstAndLaterOnesOnlyWhenNeeded) {
    const auto here = land::CityGrid{}.place(0, 0, {512, 0, 512});
    const auto centre = InterestCell::containing(here);
    for (std::uint64_t player = 1; player <= 60; ++player) {
        join(player, moved_by(here, {static_cast<float>(player) * 3.0F, 0, 0}));
    }
    InterestGrid grid{64.0F};
    grid.rebuild(sessions_);
    const auto ring_of = [&](const PlayerSession* session) {
        return InterestCell::containing(session->avatar().position()).rings_to(centre);
    };
    const auto all = grid.around(centre, 1'000);
    EXPECT_TRUE(std::ranges::is_sorted(all, {}, ring_of));
    EXPECT_EQ(ring_of(all.back()), 2);
    const auto few = grid.around(centre, 1);
    EXPECT_LT(few.size(), all.size());
    EXPECT_EQ(ring_of(few.back()), ring_of(few.front())) << "a whole ring at a time";
    EXPECT_TRUE(grid.around({centre.z, centre.y, centre.x + 500}, 1'000).empty());
}

TEST_F(InterestGridTest, GroupsHoldEveryoneOnce) {
    const land::CityGrid country;
    for (std::uint64_t player = 1; player <= 50; ++player) {
        join(player, country.place(0, 0, {static_cast<float>(player % 5) * 100.0F + 5.0F, 0, 5.0F}));
    }
    InterestGrid grid{64.0F};
    grid.rebuild(sessions_);
    EXPECT_EQ(grid.groups().size(), 5U);
    for (const auto& group : grid.groups()) {
        EXPECT_EQ(group.members.size(), 10U);
    }
}

}  // namespace
}  // namespace vw::server
