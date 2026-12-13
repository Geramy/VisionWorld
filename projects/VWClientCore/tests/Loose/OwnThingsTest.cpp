#include <VWClientCore/Loose/OwnThings.hpp>
#include <VWLoose/News/LooseMoveWire.hpp>
#include <VWLoose/News/LooseNews.hpp>
#include <VWShared/Globe/LocalFrame.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <functional>

namespace vw::client {
namespace {

using loose::Hand;
using physics::BodyId;
using physics::Real3;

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

constexpr PlayerId kAda{1};
constexpr PlayerId kBen{2};
constexpr BodyId kBall{1};
constexpr double kOneWay = 0.08;

/// A device and a server, each 80 ms away from the other. The device draws 90 pictures a
/// second and works out 30 steps.
class OwnThingsTest : public testing::Test {
protected:
    OwnThingsTest() {
        EXPECT_EQ(server_.put({.card = {kBall, loose::LooseCatalogue::number(loose::LooseKind::Ball)},
                               .place = at(0.5, 0.11)}),
                  physics::Refusal::None);
        hand_at(0.5, 0.4);
        run(2.0);
    }

    [[nodiscard]] globe::Place at(double x, double y) const { return frame_.at({x, y, 0.0}); }
    void hand_at(double x, double y, double speed_x = 0.0, double speed_y = 0.0) {
        hands_[1].place = at(x, y);
        hands_[1].speed = Real3::from(frame_.turn_to({speed_x, speed_y, 0.0}));
    }
    void run(double seconds, const std::function<void(double)>& every_picture = [](double) {}) {
        for (int i = 0; i < static_cast<int>(seconds * 90.0 + 0.5); ++i, ++picture_) {
            every_picture(i / 90.0);
            if (picture_ % 3 == 0) {
                send(own_.tick(at(0.0, 0.0), hands_, view_));
                server_tick();
            }
            std::erase_if(on_the_way_, [this](const auto& one) {
                if (one.first > picture_) {
                    return false;
                }
                one.second();
                return true;
            });
            view_.advance(1.0F / 90.0F);
            own_.advance(1.0F / 90.0F, static_cast<float>(picture_ % 3 + 1) / 3.0F);
        }
    }
    /// As it is drawn.
    [[nodiscard]] globe::Place shown() const {
        const auto own = own_.shown(kBall, hands_);
        return own ? own->place : view_.things().front().place;
    }
    [[nodiscard]] bool is_own() const { return own_.shown(kBall, hands_).has_value(); }

    globe::LocalFrame frame_ =
        globe::LocalFrame::facing_north(globe::Place::above(globe::Vector{0.36, 0.48, 0.8}, 0.0));
    loose::LooseWorld<LevelLand> server_{LevelLand{}};
    LooseView view_;
    OwnThings<LevelLand> own_{kAda, LevelLand{}};
    OwnThings<LevelLand>::Hands hands_{};

private:
    void later(std::function<void()> arrive) {
        on_the_way_.emplace_back(picture_ + static_cast<int>(kOneWay * 90.0), std::move(arrive));
    }
    void send(const OwnThings<LevelLand>::Word& word) {
        for (const auto& grip : word.grips) {
            later([this, grip] {
                const auto& hand = grip.hand();
                const auto pull = loose::LooseWire::read(hand);
                if (!grip.is_taking()) {
                    server_.let_go_after(kAda, Hand{hand.hand()}, pull);
                } else if (server_.take(kAda, Hand{hand.hand()}, BodyId{hand.thing()})) {
                    server_.wish(kAda, Hand{hand.hand()}, pull);
                }
            });
        }
        if (word.hands) {
            later([this, hands = word.hands->hands()] {
                for (const auto& hand : hands) {
                    server_.wish(kAda, Hand{hand.hand()}, loose::LooseWire::read(hand));
                }
            });
        }
    }
    void server_tick() {
        ++tick_;
        server_.stand(kAda, at(0.0, 0.0));
        server_.tick();
        news_.look(server_.state(), at(0.0, 0.0), tick_);
        packets::VWLooseNewsPacket::News sure{.server_tick = tick_, .things = {}, .holders = {}, .gone = {}};
        for (const auto& view : news_.exact()) {
            sure.things.push_back(loose::LooseWire::write(view));
        }
        const auto* hold = server_.hold_of(kBall);
        const auto holder = hold != nullptr ? static_cast<std::uint64_t>(hold->who) : 0U;
        if (holder != holder_) {
            holder_ = holder;
            sure.holders.emplace_back(holder, static_cast<std::uint32_t>(kBall), std::uint8_t{1});
        }
        if (!sure.is_empty()) {
            later([this, packet = packets::VWLooseNewsPacket{sure}] { view_.hear(packet); });
        }
        std::vector<wire::LooseMove> moves;
        for (const auto& view : news_.moves()) {
            moves.push_back(*loose::LooseMoveWire::write(view, at(0.0, 0.0), false));
        }
        if (!moves.empty()) {
            later([this, packet = packets::VWLooseMovesPacket{tick_, at(0.0, 0.0), moves}] {
                view_.hear(packet);
            });
        }
    }

    loose::LooseNews news_;
    std::vector<std::pair<int, std::function<void()>>> on_the_way_;
    std::uint64_t holder_ = 0;
    std::uint32_t tick_ = 500;
    int picture_ = 0;
};

TEST_F(OwnThingsTest, AHeldThingGoesWithTheHandWithoutWaiting) {
    ASSERT_TRUE(own_.take(Hand::Right, kBall, hands_[1], view_));
    EXPECT_FALSE(own_.take(Hand::Left, kBall, hands_[0], view_));
    run(1.0, [this](double seconds) {
        hand_at(0.5, 0.4 + 0.8 * seconds, 0.0, 0.8);
        // The middle of the ball was 29 cm below the hand.
        EXPECT_LT((shown() - at(0.5, 0.11 + 0.8 * seconds)).length(), 0.06) << seconds;
    });
    hand_at(0.5, 1.2);
    run(1.0);
    EXPECT_LT((shown() - at(0.5, 0.91)).length(), 0.002);
    EXPECT_LT((server_.look_at(kBall)->place - at(0.5, 0.91)).length(), 0.002);
}

TEST_F(OwnThingsTest, AThrowFliesOnAtOnceAndEndsWhereTheServerHasIt) {
    ASSERT_TRUE(own_.take(Hand::Right, kBall, hands_[1], view_));
    run(0.5, [this](double seconds) { hand_at(0.5, 0.4 + 2.0 * seconds, 0.0, 2.0); });
    run(0.2, [this](double seconds) {
        hand_at(0.5 + 3.0 * seconds, 1.4 + 2.0 * seconds, 3.0, 2.0);
    });
    own_.let_go(Hand::Right, hands_[1]);
    auto before = shown();
    auto furthest = 0.0;
    auto went = 0.0;
    run(0.3, [&](double) {
        const auto now = shown();
        furthest = std::max(furthest, (now - before).length());
        went += (now - before).length();
        before = now;
    });
    EXPECT_TRUE(is_own());
    EXPECT_GT(went, 0.7) << "it does not stop for the connection";
    EXPECT_LT(furthest, 0.08) << "4 cm are usual in a picture at 3.6 m/s";
    run(60.0, [&](double) {
        const auto now = shown();
        furthest = std::max(furthest, (now - before).length());
        before = now;
    });
    EXPECT_LT(furthest, 0.12) << "also when the server's word takes over";
    EXPECT_FALSE(is_own());
    EXPECT_LT((shown() - server_.look_at(kBall)->place).length(), 0.0001);
}

TEST_F(OwnThingsTest, WhoWasTooLateLosesItSoftly) {
    server_.stand(kBen, at(1.0, 0.0));
    ASSERT_TRUE(server_.take(kBen, Hand::Right, kBall));
    ASSERT_TRUE(own_.take(Hand::Right, kBall, hands_[1], view_));
    auto before = shown();
    run(0.4, [&](double) {
        EXPECT_LT((shown() - before).length(), 0.03);
        before = shown();
    });
    EXPECT_FALSE(is_own());
    EXPECT_FALSE(own_.thing_in(Hand::Right));
}

}  // namespace
}  // namespace vw::client
