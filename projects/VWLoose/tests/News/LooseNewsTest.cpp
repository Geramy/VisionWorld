#include "../World/LevelLand.hpp"

#include <VWLoose/News/LooseNews.hpp>
#include <VWLoose/World/LooseWorld.hpp>
#include <VWShared/Globe/LocalFrame.hpp>

#include <gtest/gtest.h>

namespace vw::loose::test {
namespace {

class LooseNewsTest : public testing::Test {
protected:
    void put(std::uint32_t id, double x, double height, double z = 0.0) {
        ASSERT_EQ(world_.put({.card = {physics::BodyId{id}, LooseCatalogue::number(LooseKind::Ball)},
                              .place = at(x, height, z)}),
                  physics::Refusal::None);
    }
    [[nodiscard]] globe::Place at(double x, double y, double z) const {
        return frame_.at({x, y, z});
    }
    void wait(int ticks, const globe::Place& eyes) {
        for (int i = 0; i < ticks; ++i) {
            world_.tick();
            news_.look(world_.state(), eyes, ++tick_);
            exact_ += news_.exact().size();
            moves_ += news_.moves().size();
            gone_ += news_.gone().size();
            EXPECT_LE(news_.moves().size(), LooseNews::kMostMoves);
            EXPECT_LE(news_.exact().size(), LooseNews::kMostExact);
        }
    }

    globe::LocalFrame frame_ =
        globe::LocalFrame::facing_north(globe::Place::above(globe::Vector{0.36, 0.48, 0.8}, 0.0));
    LooseWorld<LevelLand> world_{LevelLand{}};
    LooseNews news_;
    std::uint32_t tick_ = 0;
    std::size_t exact_ = 0;
    std::size_t moves_ = 0;
    std::size_t gone_ = 0;
};

TEST_F(LooseNewsTest, AThingIsToldExactlyWhenItComesAndWhenItRestsAndThenNeverAgain) {
    put(1, 3.0, 1.0);
    const auto eyes = at(0.0, 1.6, 0.0);
    wait(1, eyes);
    EXPECT_EQ(exact_, 1U);
    wait(600, eyes);
    EXPECT_EQ(exact_, 2U);
    EXPECT_GT(moves_, 5U);
    EXPECT_TRUE(world_.is_still());
    const auto before = moves_;
    wait(300, eyes);
    EXPECT_EQ(exact_, 2U);
    EXPECT_EQ(moves_, before);
    EXPECT_EQ(gone_, 0U);
}

TEST_F(LooseNewsTest, FarThingsComeSeldomerAndVeryFarOnesNotAtAll) {
    const auto count_at = [this](double metres) {
        put(1, metres, 60.0);
        LooseNews news;
        std::size_t count = 0;
        for (std::uint32_t tick = 1; tick <= 60; ++tick) {
            world_.tick();
            news.look(world_.state(), at(0.0, 60.0, 0.0), tick);
            count += news.moves().size();
        }
        world_.remove(physics::BodyId{1});
        return count;
    };
    const auto near = count_at(5.0);
    const auto far = count_at(40.0);
    EXPECT_GT(near, 2 * far);
    EXPECT_GT(far, 3U);
    EXPECT_EQ(count_at(200.0), 0U);
}

TEST_F(LooseNewsTest, InACrowdOfThingsEachHasItsTurn) {
    for (std::uint32_t i = 0; i < 100; ++i) {
        put(i + 1, 1.0 + 0.5 * (i % 10), 40.0, 0.5 * (i / 10));
    }
    const auto eyes = at(0.0, 30.0, 0.0);
    wait(6, eyes);
    EXPECT_EQ(exact_, 100U);
    std::vector<int> heard(101);
    for (int i = 0; i < 20; ++i) {
        world_.tick();
        news_.look(world_.state(), eyes, ++tick_);
        for (const auto& view : news_.moves()) {
            ++heard[static_cast<std::size_t>(view.card.body)];
        }
    }
    for (std::size_t i = 1; i <= 100; ++i) {
        EXPECT_GE(heard[i], 1) << i;
    }
}

TEST_F(LooseNewsTest, WhatIsTakenAwayOrLeftBehindIsForgotten) {
    put(1, 3.0, 0.11);
    put(2, 4.0, 0.11);
    wait(60, at(0.0, 1.6, 0.0));
    world_.remove(physics::BodyId{1});
    wait(30, at(0.0, 1.6, 0.0));
    EXPECT_EQ(gone_, 1U);
    wait(30, at(100.0, 1.6, 0.0));
    EXPECT_EQ(gone_, 2U);
}

}  // namespace
}  // namespace vw::loose::test
