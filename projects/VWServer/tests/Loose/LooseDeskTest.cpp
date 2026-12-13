#include <VWServer/Loose/LooseDesk.hpp>
#include <VWShared/Globe/LocalFrame.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <map>
#include <optional>

namespace vw::server {
namespace {

using loose::Hand;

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

/// Keeps what one device was told, as an app would.
struct Device {
    void hear(const packets::VWLooseNewsPacket& packet) {
        ++news;
        for (const auto& thing : packet.news().things) {
            things[thing.thing()] = *loose::LooseWire::read(thing);
        }
        for (const auto& holder : packet.news().holders) {
            holders[holder.thing()] = holder.player();
        }
        for (const auto thing : packet.news().gone) {
            things.erase(thing);
        }
    }
    void hear(const packets::VWLooseMovesPacket& packet) {
        ++moves;
        for (const auto& move : packet.moves()) {
            if (const auto view = loose::LooseMoveWire::read(move, packet.origin())) {
                things[move.thing()] = *view;
            }
        }
    }

    std::map<std::uint32_t, physics::BodyView> things;
    std::map<std::uint32_t, std::uint64_t> holders;
    int news = 0;
    int moves = 0;
};

/// Writes and reads every packet, as a network does.
struct Wires {
    template <typename Packet>
    void send(PeerId to, const Packet& packet) {
        auto frame = packet.to_frame();
        const auto arrived = Packet::parse(ByteView{frame}.subspan(1));
        ASSERT_TRUE(arrived);
        devices[to].hear(*arrived);
    }
    std::map<PeerId, Device> devices;
};

class LooseDeskTest : public testing::Test {
protected:
    static constexpr PlayerId kAda{1};
    static constexpr PlayerId kBen{2};
    static constexpr std::uint32_t kBall = 5;

    LooseDeskTest() {
        add(kAda, 0.0);
        add(kBen, 3.0);
        EXPECT_EQ(desk_.world().put({.card = {physics::BodyId{kBall}, loose::LooseCatalogue::number(
                                                                          loose::LooseKind::Ball)},
                                     .place = at(0.5, 0.2, 0.0)}),
                  physics::Refusal::None);
        wait(60);
    }

    void add(PlayerId who, double x) {
        guests_.push_back({PeerId{static_cast<std::uint64_t>(who)}, who, at(x, 0.0, 0.0)});
    }
    [[nodiscard]] globe::Place at(double x, double y, double z) const {
        return frame_.at({x, y, z});
    }
    void wait(int ticks) {
        for (int i = 0; i < ticks; ++i) {
            desk_.step(wires_, guests_, ++tick_);
        }
    }
    [[nodiscard]] wire::LooseHand hand(const globe::Place& place,
                                       const physics::Real3& speed = {}) {
        return loose::LooseWire::write(
            loose::Hold{.hand = Hand::Right,
                        .thing = physics::BodyId{kBall},
                        .wish = {.place = place, .turn = {}, .speed = speed, .spin = {}}},
            ++count_);
    }
    void grip(PlayerId who, bool is_taking, const wire::LooseHand& hand) {
        desk_.handle(who, packets::VWLooseGripPacket{hand, is_taking});
    }
    [[nodiscard]] Device& device(PlayerId who) {
        return wires_.devices[PeerId{static_cast<std::uint64_t>(who)}];
    }
    [[nodiscard]] globe::Place truth() {
        return desk_.world().look_at(physics::BodyId{kBall})->place;
    }

    globe::LocalFrame frame_ =
        globe::LocalFrame::facing_north(globe::Place::above(globe::Vector{0.36, 0.48, 0.8}, 0.0));
    LooseDesk<LevelLand> desk_{LevelLand{}};
    std::vector<LooseDesk<LevelLand>::Guest> guests_;
    Wires wires_;
    std::uint32_t tick_ = 0;
    std::uint32_t count_ = 0;
};

TEST_F(LooseDeskTest, EverybodyNearHearsWhereAThingCameToRest) {
    for (const auto who : {kAda, kBen}) {
        ASSERT_TRUE(device(who).things.contains(kBall));
        EXPECT_TRUE(device(who).things[kBall].is_asleep);
        EXPECT_EQ(device(who).things[kBall].place, truth());
    }
    const auto before = device(kBen).news + device(kBen).moves;
    wait(300);
    EXPECT_EQ(device(kBen).news + device(kBen).moves, before) << "what lies still costs nothing";
}

TEST_F(LooseDeskTest, WhoTakesAThingFirstHasItAndAllKnow) {
    grip(kAda, true, hand(at(0.4, 1.0, 0.0)));
    grip(kBen, true, hand(at(2.6, 1.0, 0.0)));
    wait(1);
    EXPECT_EQ(device(kAda).holders[kBall], 1U);
    EXPECT_EQ(device(kBen).holders[kBall], 1U) << "Ben was too late and is told who has it";
    for (int i = 0; i < 30; ++i) {
        desk_.handle(kAda, packets::VWLooseHandsPacket{{hand(at(0.4, 1.2, 0.0))}});
        wait(1);
    }
    EXPECT_LT((truth() - at(0.4, 1.2, 0.0)).length(), 0.02);
    EXPECT_LT((device(kBen).things[kBall].place - truth()).length(), 0.01);
}

TEST_F(LooseDeskTest, AThrowIsSeenByTheOthers) {
    grip(kAda, true, hand(at(0.4, 1.0, 0.0)));
    for (int i = 0; i < 30; ++i) {
        desk_.handle(kAda, packets::VWLooseHandsPacket{{hand(at(0.4, 1.0, 0.0))}});
        wait(1);
    }
    const auto throwing = physics::Real3::from(frame_.turn_to({0.0, 3.0, 4.0}));
    for (int i = 1; i <= 4; ++i) {
        const auto now = at(0.4, 1.0 + 0.1 * i, 0.4 * i / 3.0);
        if (i < 4) {
            desk_.handle(kAda, packets::VWLooseHandsPacket{{hand(now, throwing)}});
        } else {
            grip(kAda, false, hand(now, throwing));
        }
        wait(1);
    }
    EXPECT_EQ(device(kBen).holders[kBall], 0U);
    const auto speed = desk_.world().look_at(physics::BodyId{kBall})->speed;
    EXPECT_NEAR((speed - throwing).length(), 0.0F, 0.8F);
    const auto from = truth();
    wait(15);
    EXPECT_GT((truth() - from).length(), 1.2);
    EXPECT_LT((device(kBen).things[kBall].place - truth()).length(), 0.6);
    // It rolls far on level land.
    for (int seconds = 0; seconds < 60 && !device(kBen).things[kBall].is_asleep; ++seconds) {
        wait(30);
    }
    EXPECT_TRUE(device(kBen).things[kBall].is_asleep);
    EXPECT_EQ(device(kBen).things[kBall].place, truth());
}

TEST_F(LooseDeskTest, OldAndForeignWishesChangeNothing) {
    const auto old = hand(at(0.4, 1.4, 0.0));
    grip(kAda, true, hand(at(0.4, 1.0, 0.0)));
    for (int i = 0; i < 30; ++i) {
        desk_.handle(kAda, packets::VWLooseHandsPacket{{hand(at(0.4, 1.0, 0.0))}});
        desk_.handle(kAda, packets::VWLooseHandsPacket{{old}});
        desk_.handle(kBen, packets::VWLooseHandsPacket{{hand(at(2.6, 1.4, 0.0))}});
        grip(kBen, false, hand(at(2.6, 1.4, 0.0)));
        wait(1);
    }
    EXPECT_LT((truth() - at(0.4, 1.0, 0.0)).length(), 0.02);
}

TEST_F(LooseDeskTest, WhatALeavingPersonHeldFalls) {
    grip(kAda, true, hand(at(0.4, 1.0, 0.0)));
    wait(5);
    desk_.leave(kAda);
    guests_.erase(guests_.begin());
    wait(300);
    EXPECT_EQ(device(kBen).holders[kBall], 0U);
    EXPECT_EQ(device(kBen).things[kBall].place, truth());
    EXPECT_LT((truth() - at(0.4, 0.0, 0.0)).length(), 1.0);
}

TEST_F(LooseDeskTest, HoldersAreToldOnlyWhenTheyChange) {
    HolderNews news;
    std::vector<loose::Hold> holds{{.who = kAda, .thing = physics::BodyId{3}},
                                   {.who = kBen, .thing = physics::BodyId{7}}};
    news.look(holds);
    EXPECT_EQ(news.changed().size(), 2U);
    news.look(holds);
    EXPECT_TRUE(news.changed().empty());
    holds[0].who = kBen;
    holds[1].thing = physics::BodyId{5};
    news.look(holds);
    ASSERT_EQ(news.changed().size(), 3U);
    EXPECT_EQ(news.changed()[0].player(), 2U);
    EXPECT_EQ(news.changed()[1].thing(), 5U);
    EXPECT_EQ(news.changed()[2].player(), 0U);
    news.look({});
    EXPECT_EQ(news.changed().size(), 2U);
}

}  // namespace
}  // namespace vw::server
