#include "TestWorld.hpp"

#include <gtest/gtest.h>

#include <cmath>

namespace vw::physics::test {
namespace {

TEST(PileTest, NothingFallsThroughHillyGround) {
    constexpr std::uint32_t kCount = 300;
    const Waves waves{4.0};
    auto world = world_with(waves, Settings{}, 1);
    drop(world, kCount, 8.0);
    for (int i = 0; i < 1200; ++i) {
        world.step();
    }
    std::uint32_t below = 0;
    std::uint32_t broken = 0;
    for (std::uint32_t i = 0; i < kCount; ++i) {
        const auto view = *world.look_at(BodyId{i});
        below += view.place.height() < waves.height_at(view.place.up()) ? 1 : 0;
        broken += std::isfinite(view.speed.length() + view.spin.length()) ? 0 : 1;
    }
    EXPECT_EQ(below, 0U);
    EXPECT_EQ(broken, 0U);
    EXPECT_LT(world.state().memory().awake.size(), 40U);
}

}  // namespace
}  // namespace vw::physics::test
