#include <VWLoose/News/LooseMoveWire.hpp>
#include <VWLoose/Things/LooseCatalogue.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <random>

namespace vw::loose {
namespace {

const globe::Place kOrigin = globe::Place::above(globe::Vector{0.36, 0.48, 0.8}, 12.0);

[[nodiscard]] physics::BodyView ball_at(const globe::Vector& way) {
    physics::BodyView view;
    view.card = {physics::BodyId{7}, LooseCatalogue::number(LooseKind::Ball)};
    view.place = globe::Place::at(kOrigin.from_centre() + way);
    return view;
}

TEST(LooseMoveWireTest, AMovingThingArrivesAlmostAsItWas) {
    std::mt19937 random{4};
    std::uniform_real_distribution<float> any{-1.0F, 1.0F};
    for (int i = 0; i < 2000; ++i) {
        const auto reach = i % 2 == 0 ? 30.0 : 120.0;
        auto view = ball_at({reach * any(random), reach * any(random), reach * any(random)});
        view.turn = physics::Turn{any(random), any(random), any(random), any(random)}.normalized();
        view.speed = {20.0F * any(random), 20.0F * any(random), 20.0F * any(random)};
        view.spin = {30.0F * any(random), 30.0F * any(random), 30.0F * any(random)};
        const auto move = LooseMoveWire::write(view, kOrigin, i % 3 == 0);
        ASSERT_TRUE(move);
        const auto read = LooseMoveWire::read(*move, kOrigin);
        ASSERT_TRUE(read);
        EXPECT_EQ(read->card.body, view.card.body);
        EXPECT_EQ(read->card.kind, view.card.kind);
        EXPECT_EQ(LooseMoveWire::is_held(*move), i % 3 == 0);
        EXPECT_LT((read->place - view.place).length(), reach < 31.0 ? 0.001 : 0.004);
        const auto change = read->turn * view.turn.back();
        EXPECT_LT((physics::Real3{change.x, change.y, change.z}.length()), 0.0002F);
        EXPECT_LT((read->speed - view.speed).length(), 0.004F);
        EXPECT_LT((read->spin - view.spin).length(), 0.004F);
    }
}

TEST(LooseMoveWireTest, NothingFarAwayOrUnknownIsWrittenOrRead) {
    EXPECT_FALSE(LooseMoveWire::write(ball_at({200.0, 0.0, 0.0}), kOrigin, false));
    EXPECT_FALSE(LooseMoveWire::read(wire::LooseMove{}, kOrigin));
    const auto with = [](std::uint32_t thing, std::uint16_t kind, std::int16_t part) {
        return wire::LooseMove{thing, kind, 0, 0, 0, part, part, part, 0, 0, 0, 0, 0, 0, 3, 0};
    };
    EXPECT_TRUE(LooseMoveWire::read(with(7, 1, 0), kOrigin));
    EXPECT_FALSE(LooseMoveWire::read(with(0, 1, 0), kOrigin));
    EXPECT_FALSE(LooseMoveWire::read(with(7, 999, 0), kOrigin));
    // However strange the turn, what comes out is one.
    const auto strange = with(7, 1, 32767);
    const auto turn = LooseMoveWire::read(strange, kOrigin)->turn;
    EXPECT_NEAR(turn.x * turn.x + turn.y * turn.y + turn.z * turn.z + turn.w * turn.w, 1.0F,
                1.0e-5F);
}

}  // namespace
}  // namespace vw::loose
