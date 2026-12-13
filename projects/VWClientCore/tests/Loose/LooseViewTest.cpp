#include <VWClientCore/Loose/LooseView.hpp>
#include <VWLoose/News/LooseMoveWire.hpp>
#include <VWLoose/News/LooseNews.hpp>
#include <VWLoose/News/LooseWire.hpp>
#include <VWLoose/World/LooseWorld.hpp>
#include <VWShared/Globe/LocalFrame.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <functional>
#include <random>

namespace vw::client {
namespace {

using physics::BodyId;

class LevelLand : public physics::IGround<LevelLand> {
public:
    static constexpr physics::PartId kId{20};

private:
    friend class physics::IGround<LevelLand>;
    [[nodiscard]] bool do_heights(const physics::GroundWindow&, std::span<float> heights) const {
        std::ranges::fill(heights, 0.0F);
        return true;
    }
};

constexpr BodyId kBall{1};
constexpr double kFrame = 1.0 / 90.0;

/// A server with some things, a connection that is late, uneven and loses some, and a device
/// that draws 90 pictures a second.
class LooseViewTest : public testing::Test {
protected:
    void put(BodyId thing, loose::LooseKind kind, double x, double y, physics::Real3 speed = {}) {
        ASSERT_EQ(world_.put({.card = {thing, loose::LooseCatalogue::number(kind)},
                              .place = frame_.at({x, y, 0.0}),
                              .speed = physics::Real3::from(frame_.turn_to(speed.wide()))}),
                  physics::Refusal::None);
    }

    void run(double seconds, const std::function<void()>& every_picture) {
        for (const auto end = now_ + seconds; now_ < end; now_ += kFrame) {
            if (now_ >= next_tick_) {
                next_tick_ += 1.0 / 30.0;
                tick();
            }
            std::erase_if(on_the_way_, [this](const auto& one) {
                if (one.first > now_) {
                    return false;
                }
                one.second();
                return true;
            });
            view_.advance(static_cast<float>(kFrame));
            every_picture();
        }
    }
    void run(double seconds) {
        run(seconds, [] {});
    }
    [[nodiscard]] const ShownThing& ball() const { return view_.things().front(); }
    [[nodiscard]] double across() const {
        return (ball().place - frame_.at({0.0, 0.0, 0.0})).dot(frame_.turn_to({1.0, 0.0, 0.0}));
    }

    globe::LocalFrame frame_ =
        globe::LocalFrame::facing_north(globe::Place::above(globe::Vector{0.36, 0.48, 0.8}, 0.0));
    loose::LooseWorld<LevelLand> world_{LevelLand{}};
    LooseView view_;

private:
    void tick() {
        ++tick_;
        world_.tick();
        const auto eyes = frame_.at({0.0, 1.6, 0.0});
        news_.look(world_.state(), eyes, tick_);
        packets::VWLooseNewsPacket::News sure{.server_tick = tick_, .things = {}, .holders = {}, .gone = {}};
        for (const auto& view : news_.exact()) {
            sure.things.push_back(loose::LooseWire::write(view));
        }
        if (!sure.is_empty()) {
            send(false, [this, packet = packets::VWLooseNewsPacket{sure}] { view_.hear(packet); });
        }
        std::vector<wire::LooseMove> moves;
        for (const auto& view : news_.moves()) {
            moves.push_back(*loose::LooseMoveWire::write(view, eyes, false));
        }
        if (!moves.empty()) {
            send(true, [this, packet = packets::VWLooseMovesPacket{tick_, eyes, moves}] {
                view_.hear(packet);
            });
        }
    }
    void send(bool may_be_lost, std::function<void()> arrive) {
        const auto chance = random_() % 100;
        if (!may_be_lost || chance >= 10) {
            on_the_way_.emplace_back(now_ + 0.05 + 0.0003 * static_cast<double>(random_() % 100),
                                     std::move(arrive));
        }
    }

    loose::LooseNews news_;
    std::vector<std::pair<double, std::function<void()>>> on_the_way_;
    std::mt19937 random_{5};
    double now_ = 0.0;
    double next_tick_ = 0.0;
    std::uint32_t tick_ = 1000;
};

TEST_F(LooseViewTest, ABallRollsEvenlyThoughItsNewsComesUnevenly) {
    put(kBall, loose::LooseKind::Ball, 0.0, 0.11, {4.0F, 0.0F, 0.0F});
    run(1.0);
    auto before = across();
    auto fastest = 0.0;
    auto slowest = 100.0;
    run(1.5, [&] {
        const auto speed = (across() - before) / kFrame;
        before = across();
        fastest = std::max(fastest, speed);
        slowest = std::min(slowest, speed);
    });
    EXPECT_GT(slowest, 1.0);
    EXPECT_LT(fastest, 4.2);
}

TEST_F(LooseViewTest, WhatComesToRestIsShownExactlyWhereItLies) {
    put(kBall, loose::LooseKind::Ball, 0.0, 3.0, {1.0F, 0.0F, 0.0F});
    run(30.0);
    ASSERT_TRUE(world_.is_still());
    EXPECT_EQ(ball().place, world_.look_at(kBall)->place);
}

TEST_F(LooseViewTest, APushIsShownWithoutAJump) {
    put(kBall, loose::LooseKind::Ball, 0.0, 0.11);
    run(5.0);
    world_.push(kBall, physics::Real3::from(frame_.turn_to({1.35, 0.0, 0.0})));
    auto before = across();
    auto furthest = 0.0;
    run(1.0, [&] {
        furthest = std::max(furthest, std::abs(across() - before));
        before = across();
    });
    // 3 m/s are 3.3 cm for each picture.
    EXPECT_LT(furthest, 0.05);
    EXPECT_GT(across(), 1.5);
}

}  // namespace
}  // namespace vw::client
