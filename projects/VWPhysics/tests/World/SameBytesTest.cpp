#include "TestWorld.hpp"

#include <gtest/gtest.h>

namespace vw::physics::test {
namespace {

constexpr std::uint32_t kCount = 120;
constexpr int kSteps = 400;

[[nodiscard]] std::uint64_t run(unsigned threads) {
    auto world = world_with(Waves{3.0}, Settings{}, threads);
    drop(world, kCount, 6.0);
    for (int i = 0; i < kSteps; ++i) {
        world.step();
    }
    return Fingerprint::of(world, kCount);
}

/// The number was written down on arm64. x86_64 has to find the same one.
TEST(SameBytesTest, EveryProcessorGetsTheSameWorld) {
    EXPECT_EQ(run(1), 15'082'143'546'194'292'396U);
}

TEST(SameBytesTest, ThreadsChangeNothing) {
    EXPECT_EQ(run(1), run(4));
}

TEST(SameBytesTest, WhatIsFarAwayChangesNothing) {
    auto alone = world_with(Waves{3.0}, Settings{}, 1);
    auto shared = world_with(Waves{3.0}, Settings{}, 1);
    drop(alone, kCount, 6.0);
    // More things elsewhere, put in first, so that every thing has another place in memory.
    const Field field;
    for (std::uint32_t i = 0; i < 50; ++i) {
        ASSERT_EQ(shared.put({.card = {BodyId{1000 + i}, kBox}, .made = {},
                              .place = field.at(300.0 + 0.9 * i, 0.0, 6.0), .turn = field.turn(),
                              .speed = {}, .spin = {}}),
                  Refusal::None);
    }
    drop(shared, kCount, 6.0);
    for (int i = 0; i < kSteps; ++i) {
        alone.step();
        shared.step();
    }
    EXPECT_EQ(Fingerprint::of(alone, kCount), Fingerprint::of(shared, kCount));
}

TEST(SameBytesTest, GoingBackLeadsToTheSameStepsAgain) {
    auto world = world_with(Waves{3.0}, Settings{}, 1);
    drop(world, kCount, 6.0);
    for (const int before : {20, 100, 300}) {
        for (int i = 0; i < before; ++i) {
            world.step();
        }
        WorldMemory memory;
        world.save(memory);
        for (int i = 0; i < 10; ++i) {
            world.step();
        }
        const auto first = Fingerprint::of(world, kCount);
        world.push(BodyId{3}, {50.0F, 0.0F, 0.0F});
        world.remove(BodyId{4});
        world.step();
        world.go_back(memory);
        for (int i = 0; i < 10; ++i) {
            world.step();
        }
        EXPECT_EQ(Fingerprint::of(world, kCount), first);
    }
}

}  // namespace
}  // namespace vw::physics::test
