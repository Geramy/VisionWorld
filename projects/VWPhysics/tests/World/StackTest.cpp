#include "TestWorld.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <vector>

namespace vw::physics::test {
namespace {

template <typename World>
[[nodiscard]] double furthest_moved(const World& world, const std::vector<globe::Place>& from) {
    double most = 0.0;
    for (std::uint32_t i = 0; i < from.size(); ++i) {
        most = std::max(most, (world.look_at(BodyId{i})->place - from[i]).length());
    }
    return most;
}

template <typename World>
[[nodiscard]] std::vector<globe::Place> build(World& world, const std::vector<globe::Place>& places) {
    for (std::uint32_t i = 0; i < places.size(); ++i) {
        EXPECT_EQ(world.put({.card = {BodyId{i}, kBox}, .made = {}, .place = places[i],
                             .turn = Field{}.turn(), .speed = {}, .spin = {}}),
                  Refusal::None);
    }
    return places;
}

TEST(StackTest, ATowerOfFifteenStandsAndSleeps) {
    auto world = world_with(Waves{}, Settings{}, 1);
    std::vector<globe::Place> places;
    for (int i = 0; i < 15; ++i) {
        places.push_back(Field{}.beside(0.0, 0.0, 0.5 + i));
    }
    const auto from = build(world, places);
    int slept_after = 0;
    for (int i = 1; i <= 20 * kASecond; ++i) {
        world.step();
        if (slept_after == 0 && world.state().memory().awake.empty()) {
            slept_after = i;
        }
    }
    EXPECT_LT(furthest_moved(world, from), 0.1);
    EXPECT_GT(slept_after, 0);
    RecordProperty("slept_after_steps", slept_after);
}

TEST(StackTest, APyramidOfTenRowsStandsAndSleeps) {
    auto world = world_with(Waves{}, Settings{}, 1);
    std::vector<globe::Place> places;
    for (int row = 0; row < 10; ++row) {
        for (int i = 0; i < 10 - row; ++i) {
            places.push_back(Field{}.beside(1.05 * i + 0.525 * row, 0.0, 0.5 + row));
        }
    }
    const auto from = build(world, places);
    for (int i = 0; i < 20 * kASecond; ++i) {
        world.step();
    }
    EXPECT_LT(furthest_moved(world, from), 0.1);
    EXPECT_TRUE(world.state().memory().awake.empty());
}

TEST(StackTest, ABallWakesASleepingTower) {
    auto world = world_with(Waves{}, Settings{}, 1);
    const Field field;
    std::vector<globe::Place> places;
    for (int i = 0; i < 5; ++i) {
        places.push_back(field.beside(0.0, 0.0, 0.5 + i));
    }
    const auto from = build(world, places);
    for (int i = 0; i < 10 * kASecond && !world.state().memory().awake.empty(); ++i) {
        world.step();
    }
    ASSERT_TRUE(world.state().memory().awake.empty());
    // As heavy as one of the boxes.
    const BodyKind heavy{.shape = kUnitBall, .material = kWood, .kilograms = 600.0F};
    ASSERT_EQ(world.put({.card = {BodyId{100}, {}}, .made = heavy,
                         .place = field.beside(-6.0, 0.0, 3.0), .turn = field.turn(),
                         .speed = Real3::from(field.east * 25.0), .spin = {}}),
              Refusal::None);
    for (int i = 0; i < kASecond; ++i) {
        world.step();
    }
    EXPECT_GT(furthest_moved(world, from), 0.3);
}

}  // namespace
}  // namespace vw::physics::test
