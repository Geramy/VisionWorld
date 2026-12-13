#include "TestWorld.hpp"

#include <gtest/gtest.h>

#include <cmath>

namespace vw::physics::test {
namespace {

TEST(PileTest, HeapsOnHillyGroundFallAsleepAndNothingFallsThrough) {
    constexpr std::uint32_t kCount = 300;
    constexpr int kHeaps = 10;
    const Waves waves{4.0};
    Settings settings;
    settings.ground = kGrass;
    int calm = 0;
    for (int heap = 0; heap < kHeaps; ++heap) {
        auto world = world_with(waves, settings, 1);
        drop(world, kCount, 7.5 + 0.17 * heap);
        for (int i = 0; i < 40 * kASecond; ++i) {
            world.step();
        }
        // Some balls may still roll.
        calm += world.state().memory().awake.size() < 40U ? 1 : 0;
        for (std::uint32_t i = 0; i < kCount; ++i) {
            const auto view = *world.look_at(BodyId{i});
            EXPECT_GE(view.place.height(), waves.height_at(view.place.up())) << i;
            EXPECT_TRUE(std::isfinite(view.speed.length() + view.spin.length())) << i;
        }
    }
    // 117 of 120 did when it was measured. Before things could fall asleep while they still
    // settle it was 64, as one that slides a centimetre kept all others awake.
    EXPECT_GE(calm, kHeaps - 1);
}

}  // namespace
}  // namespace vw::physics::test
