#include "../../../VWNature/tests/Planet/SmallPlanet.hpp"
#include "../World/TwoInAWorld.hpp"

#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>
#include <thread>

namespace vw::server {
namespace {

using namespace std::chrono_literals;

/// On a planet whose land has to be worked out first.
class WaitingTravelsTest : public TwoInAWorld {
protected:
    static bool is_gentle(float metres) { return metres > 50.0F && metres < 400.0F; }
    static WorldRules rules() {
        WorldRules rules;
        rules.land = nature::SmallPlanet::land();
        rules.spawn = nature::SmallPlanet::place_where(rules.land, is_gentle);
        rules.land.prepare_around(rules.spawn);
        rules.land.finish();
        return rules;
    }

    WaitingTravelsTest() : TwoInAWorld(rules()) {}

    /// Where nobody knows the land yet.
    const wire::WorldPosition far_ = [this] {
        const auto asked = nature::SmallPlanet::land();
        return nature::SmallPlanet::place_where(asked, is_gentle, [&](const wire::WorldPosition& place) {
            return metres_between(place, rules_.spawn) > 300'000.0F && !asked.known_ground_at(place);
        });
    }();
};

TEST_F(WaitingTravelsTest, OthersSeeATravellerGoAndTheyGetTheNewLand) {
    join_both();
    ada_.send(packets::VWTravelRequestPacket::to_place(1, 0, far_));
    step();
    EXPECT_FALSE(ada_.travel) << "nobody knows the land there yet";
    work_out_land(far_);
    wait_for_news();
    ASSERT_EQ(ada_.travel, packets::TravelResult::Granted);
    EXPECT_FALSE(grace_.avatars.contains(ada_.player));
    EXPECT_TRUE(grace_.names.empty());
    for (int i = 0; i < 100; ++i) {
        step();
        world_.land().maker().finish();
    }
    const auto& place = ada_.avatars.at(ada_.player).position();
    EXPECT_LT(length(offset_between(place, far_)), 200.0F);
    ASSERT_TRUE(ada_.land.height_at(place));
    EXPECT_NEAR(*ada_.land.height_at(place), height_of(place), 0.001F);
}

TEST_F(WaitingTravelsTest, WhoWaitsForAJourneyMayNotAskForAnother) {
    join_both();
    ada_.send(packets::VWTravelRequestPacket::to_place(1, 0, far_));
    step();
    ada_.send(packets::VWTravelRequestPacket::to_place(2, 0, moved_by(far_, {200'000, 0, 0})));
    step();
    EXPECT_EQ(ada_.travel, packets::TravelResult::TooSoon);
    work_out_land(far_);
    wait_for_news();
    EXPECT_EQ(ada_.travel, packets::TravelResult::Granted);
    EXPECT_LT(length(offset_between(ada_.avatars.at(ada_.player).position(), far_)), 200.0F);
}

TEST_F(WaitingTravelsTest, WhoWaitsForAJourneyIsNotIdle) {
    join_both();
    ada_.send(packets::VWTravelRequestPacket::to_place(1, 0, far_));
    for (std::uint32_t i = 1; i <= 20; ++i) {
        grace_.send(move(i, 0));
        step(1s);
    }
    EXPECT_EQ(world_.player_count(), 2U);
}

TEST_F(WaitingTravelsTest, SomeoneWhoKeepsAskingForFarPlacesDoesNotHoldUpOthers) {
    join_both();
    const auto far = [&](int number) {
        return moved_by(rules_.spawn, {30'000.0F * static_cast<float>(number), 0, 60'000});
    };
    auto asked = 0;
    auto granted = 0;
    const auto ask_again = [&] {
        ++asked;
        ada_.send(packets::VWTravelRequestPacket::to_place(static_cast<std::uint32_t>(asked), 0,
                                                           far(asked % 60)));
        step();
        granted += ada_.travel == packets::TravelResult::Granted ? 1 : 0;
        ada_.travel.reset();
    };
    for (int i = 0; i < 50; ++i) {
        ask_again();
    }
    grace_.send(packets::VWTravelRequestPacket::to_place(1, 0, far(-1)));
    const auto gives_up_at = std::chrono::steady_clock::now() + 120s;
    while (!grace_.travel && granted <= 2 && std::chrono::steady_clock::now() < gives_up_at) {
        ask_again();
        std::this_thread::sleep_for(5ms);
    }
    EXPECT_TRUE(grace_.travel);
    EXPECT_LE(granted, 2) << "they take turns";
}

}  // namespace
}  // namespace vw::server
