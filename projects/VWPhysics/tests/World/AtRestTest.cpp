#include "TestWorld.hpp"

#include <gtest/gtest.h>

#include <algorithm>

namespace vw::physics::test {
namespace {

constexpr std::uint32_t kTower = 6;
constexpr std::uint32_t kLoose = 100;

/// At 30 steps a second what falls gets 11 mm away in its first step. That is more than
/// what counts as touching, so whoever stood on it must be woken by the touch itself.
[[nodiscard]] auto level_world() {
    Settings settings;
    settings.step_seconds = 1.0F / 30.0F;
    settings.parts_per_step = 8;
    return world_with(Waves{}, settings, 1);
}

template <typename World>
void put_tower_at_rest(World& world) {
    const Field field;
    for (std::uint32_t i = 0; i < kTower; ++i) {
        ASSERT_EQ(world.put({.card = {BodyId{i}, kBox}, .made = {},
                             .place = field.beside(0.0, 0.0, 0.5 + i), .turn = field.turn(),
                             .speed = {9.0F, 0.0F, 0.0F}, .spin = {}, .is_at_rest = true}),
                  Refusal::None);
    }
}

template <typename World>
void put_ball(World& world, const globe::Place& place, const Real3& speed) {
    ASSERT_EQ(world.put({.card = {BodyId{kLoose}, kBall}, .made = {}, .place = place,
                         .turn = Field{}.turn(), .speed = speed, .spin = {}}),
              Refusal::None);
}

template <typename World>
void run(World& world, int steps) {
    for (int i = 0; i < steps; ++i) {
        world.step();
    }
}

template <typename World>
[[nodiscard]] std::size_t awake(const World& world) {
    return world.state().memory().awake.size();
}

template <typename World>
[[nodiscard]] double height_of(const World& world, std::uint32_t body) {
    return world.look_at(BodyId{body})->place.height();
}

TEST(AtRestTest, ATowerStaysAsleepWhereItWasPut) {
    auto world = level_world();
    put_tower_at_rest(world);
    const auto before = Fingerprint::of(world, kTower);
    EXPECT_EQ(awake(world), 0U);
    run(world, 120);
    EXPECT_EQ(awake(world), 0U);
    EXPECT_EQ(Fingerprint::of(world, kTower), before);
}

TEST(AtRestTest, WhatIsPutBesideItWakesNobody) {
    auto world = level_world();
    put_tower_at_rest(world);
    put_ball(world, Field{}.beside(3.0, 0.0, 0.5), {});
    run(world, 30);
    EXPECT_LE(awake(world), 1U);
}

TEST(AtRestTest, ThrownAwayFromUnderItTheTowerFalls) {
    auto world = level_world();
    put_tower_at_rest(world);
    world.push(BodyId{0}, Real3::from(Field{}.east * 12'000.0));
    world.step();
    EXPECT_EQ(awake(world), kTower);
    run(world, 120);
    EXPECT_LT(height_of(world, kTower - 1), kTower - 1.0);
}

TEST(AtRestTest, WhenTheLowestIsRemovedTheTowerFalls) {
    auto world = level_world();
    put_tower_at_rest(world);
    world.remove(BodyId{0});
    world.step();
    EXPECT_EQ(awake(world), kTower - 1);
    run(world, 300);
    EXPECT_NEAR(height_of(world, 1), 0.5, 0.1);
    EXPECT_EQ(awake(world), 0U);
}

TEST(AtRestTest, ChangedLandWakesIt) {
    auto world = level_world();
    put_tower_at_rest(world);
    const auto up = world.look_at(BodyId{0})->place.from_centre();
    world.ground_changed(globe::PieceId::containing(up, globe::PieceId::kFinest));
    world.step();
    EXPECT_EQ(awake(world), kTower);
}

TEST(AtRestTest, ABallThatHitsItWakesAll) {
    auto world = level_world();
    put_tower_at_rest(world);
    const Field field;
    put_ball(world, field.beside(-4.0, 0.0, 2.5), Real3::from(field.east * 20.0));
    std::size_t most = 0;
    for (int i = 0; i < 30; ++i) {
        world.step();
        most = std::max(most, awake(world));
    }
    EXPECT_EQ(most, kTower + 1);
}

/// The other way round: it comes to lie under something that is awake.
TEST(AtRestTest, WhatIsAwakeFindsIt) {
    auto world = level_world();
    const Field field;
    put_ball(world, field.beside(0.0, 0.0, 2.0), {});
    world.step();
    ASSERT_EQ(world.put({.card = {BodyId{0}, kBox}, .made = {},
                         .place = field.beside(0.0, 0.0, 0.5), .turn = field.turn(),
                         .speed = {}, .spin = {}, .is_at_rest = true}),
              Refusal::None);
    run(world, 300);
    EXPECT_GT(height_of(world, kLoose), 1.4);
}

TEST(AtRestTest, GoingBackKeepsThatItHasMetNobody) {
    auto world = level_world();
    put_tower_at_rest(world);
    WorldMemory memory;
    world.save(memory);
    const auto story = [&world] {
        world.push(BodyId{0}, Real3::from(Field{}.east * 12'000.0));
        run(world, 60);
        return Fingerprint::of(world, kTower);
    };
    const auto first = story();
    world.go_back(memory);
    EXPECT_EQ(awake(world), 0U);
    EXPECT_EQ(story(), first);
}

TEST(AtRestTest, OnceAwakeItSleepsLikeAllOthers) {
    auto world = level_world();
    put_tower_at_rest(world);
    world.push(BodyId{0}, {0.01F, 0.0F, 0.0F});
    world.step();
    EXPECT_EQ(awake(world), kTower);
    run(world, 600);
    EXPECT_EQ(awake(world), 0U);
    for (std::uint32_t i = 0; i < kTower; ++i) {
        const auto& table = world.state().memory().table;
        EXPECT_FALSE(table.bodies[table.find(BodyId{i})].is_unmet);
    }
}

}  // namespace
}  // namespace vw::physics::test
