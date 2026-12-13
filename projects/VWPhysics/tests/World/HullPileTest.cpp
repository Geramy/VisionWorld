#include "TestWorld.hpp"

#include <gtest/gtest.h>

#include <array>
#include <cmath>

namespace vw::physics::test {
namespace {

constexpr ShapeId kStoneShape{10};
constexpr ShapeId kPrismShape{11};
constexpr KindId kStone{10};
constexpr KindId kPrism{11};

/// A stone with 14 corners and a roof with three long sides.
[[nodiscard]] Catalogue with_hulls() {
    auto all = catalogue();
    constexpr float k = 0.35F;
    const std::array<Real3, 14> stone{{{k, k, k}, {k, k, -k}, {k, -k, k}, {k, -k, -k},
                                       {-k, k, k}, {-k, k, -k}, {-k, -k, k}, {-k, -k, -k},
                                       {0.6F, 0.0F, 0.0F}, {-0.5F, 0.0F, 0.0F},
                                       {0.0F, 0.5F, 0.0F}, {0.0F, -0.5F, 0.0F},
                                       {0.0F, 0.0F, 0.5F}, {0.0F, 0.0F, -0.5F}}};
    const std::array<Real3, 6> prism{{{-0.5F, 0.0F, -0.6F}, {0.5F, 0.0F, -0.6F},
                                      {0.0F, 0.8F, -0.6F}, {-0.5F, 0.0F, 0.6F},
                                      {0.5F, 0.0F, 0.6F}, {0.0F, 0.8F, 0.6F}}};
    EXPECT_EQ(all.add(kStoneShape, stone), Refusal::None);
    EXPECT_EQ(all.add(kPrismShape, prism), Refusal::None);
    EXPECT_EQ(all.add(kStone, BodyKind{.shape = kStoneShape, .material = kWood}), Refusal::None);
    EXPECT_EQ(all.add(kPrism, BodyKind{.shape = kPrismShape, .material = kWood}), Refusal::None);
    return all;
}

TEST(HullPileTest, ARoofLiesOnAnyOfItsSides) {
    PhysicsWorld world{with_hulls(), Settings{}, Crew{ProcessorBackEnd{1}}, BallGravity{},
                       Waves{0.0}};
    const Field field;
    constexpr std::uint32_t kCount = 12;
    for (std::uint32_t i = 0; i < kCount; ++i) {
        const auto east = Real3::from(field.east) * (0.5F * static_cast<float>(i));
        auto turn = field.turn();
        for (std::uint32_t k = 0; k < i; ++k) {
            turn = turn.turned_by(east * (0.1F / static_cast<float>(i)) * 6.0F);
        }
        ASSERT_EQ(world.put({.card = {BodyId{i}, kPrism}, .place = field.at(3.0 * i, 0.0, 1.0),
                             .turn = turn}),
                  Refusal::None);
    }
    for (int i = 0; i < 10 * kASecond; ++i) {
        world.step();
        for (std::uint32_t k = 0; k < kCount; ++k) {
            // The middle is 23 cm from the nearest side.
            ASSERT_GT(world.look_at(BodyId{k})->place.height(), 0.2) << k << " in step " << i;
        }
    }
    EXPECT_TRUE(world.state().memory().awake.empty());
}

TEST(HullPileTest, StonesAndRoofsLieStillAboveTheGround) {
    constexpr std::uint32_t kCount = 100;
    const Waves waves{2.0};
    PhysicsWorld world{with_hulls(), Settings{}, Crew{ProcessorBackEnd{1}}, BallGravity{}, waves};
    const Field field;
    for (std::uint32_t i = 0; i < kCount; ++i) {
        const auto turn = field.turn().turned_by({0.2F * static_cast<float>(i % 5), 0.1F, 0.3F});
        ASSERT_EQ(world.put({.card = {BodyId{i}, i % 2 == 0 ? kStone : kPrism},
                             .place = field.at(1.4 * (i % 5), 1.4 * (i / 5 % 5), 4.0 + 1.5 * (i / 25)),
                             .turn = turn}),
                  Refusal::None);
    }
    for (int i = 0; i < 25 * kASecond; ++i) {
        world.step();
    }
    for (std::uint32_t i = 0; i < kCount; ++i) {
        const auto view = *world.look_at(BodyId{i});
        EXPECT_GT(view.place.height(), waves.height_at(view.place.up()) + 0.1) << i;
        EXPECT_LT(view.speed.length(), 0.5F) << i;
    }
    EXPECT_LT(world.state().memory().awake.size(), kCount / 4);
}

}  // namespace
}  // namespace vw::physics::test
