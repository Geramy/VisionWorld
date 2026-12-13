#include <VWClientCore/Things/ThingDesk.hpp>

#include "../World/Cities.hpp"
#include "BuildersClient.hpp"

#include <VWShared/Things/CityFrame.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <optional>
#include <string>
#include <variant>

namespace vw::client {
namespace {

using things::Thing;

const things::CityFrame city{kCities.at(0, 0)};

/// How high above the sea the ground has to be there to be at that height in the city.
float level(const wire::WorldPosition& place, float height) {
    const auto there = city.local(place);
    return height_of(city.world(avatar::Vector3{there.x, height, there.z}));
}

class ThingDeskTest : public testing::Test {
protected:
    static constexpr ThingId kBox{3};

    void SetUp() override {
        client.show({{.id = kBox, .pose = {.place = things::ThingPlace::at({100, 2, 94})}}});
        frame({});
    }

    void frame(const std::optional<Pinch>& pinch, float seconds = 0.1F) {
        link.run(client);
        claims.update({.walking = {}, .other = pinch});
        desk.update(claims, scene, seconds);
    }
    Pinch pinch(std::uint32_t number, float x) {
        return {.number = number, .x = x, .y = 1, .z = -0.5F, .use = PinchUse::Clicks};
    }
    /// Where the player sees the box.
    avatar::Vector3 box() {
        avatar::Vector3 place{-1.0F, -1.0F, -1.0F};
        desk.moment().for_each([&](const auto&, const Thing& thing) {
            place = thing.id == kBox ? thing.pose.place.metres() : place;
        });
        return place;
    }
    float box_x() { return box().x; }
    float box_y() { return box().y; }

    ThingsLink link;
    BuildersClient client;
    std::vector<std::string> told;
    ThingDesk desk{link, [this](std::string words) { told.push_back(std::move(words)); }};
    PinchClaims claims;
    ThingDesk::Scene scene{.room = {},
                           .head = {.y = 1.6F},
                           .scene = client::Scene{kCities.place(0, 0, {100, 0, 100})}};
};

TEST_F(ThingDeskTest, AHandMovesWhatItHolds) {
    desk.take(kBox, GripWay::Move);
    ASSERT_EQ(told.size(), 1U);
    frame(pinch(1, 0.0F));
    EXPECT_FALSE(claims.unclaimed().other) << "nothing else opens or walks with that pinch";
    frame(pinch(1, 0.1F));
    EXPECT_NEAR(box_x(), 101.0F, 0.02F) << "it is ten arms away";
    EXPECT_TRUE(client.asked.empty());
    frame({});
    frame({});
    ASSERT_EQ(client.asked.size(), 1U);
    const auto& change = std::get<things::ChangeThing>(client.asked[0]);
    EXPECT_NEAR(change.pose.place.metres().x, 101.0F, 0.02F);
    EXPECT_NEAR(box_x(), 101.0F, 0.02F) << "it stays there while the server stores it";

    client.answer(0, land::Refusal::NotAllowedHere);
    frame({});
    frame({});
    EXPECT_EQ(box_x(), 100.0F);
    EXPECT_EQ(told.size(), 2U);
}

TEST_F(ThingDeskTest, ATapEndsIt) {
    desk.take(kBox, GripWay::Size);
    frame(pinch(1, 0.0F));
    frame(pinch(1, 0.005F));
    frame({});
    EXPECT_FALSE(desk.is_holding());
    frame(pinch(2, 0.0F));
    EXPECT_TRUE(claims.unclaimed().other);
    EXPECT_TRUE(client.asked.empty());
}

TEST_F(ThingDeskTest, ALongPinchThatDoesNotMoveIsNoTap) {
    desk.take(kBox, GripWay::Move);
    for (int i = 0; i < 6; ++i) {
        frame(pinch(1, 0.0F));
    }
    frame({});
    EXPECT_TRUE(desk.is_holding());
    frame({}, 21.0F);
    EXPECT_FALSE(desk.is_holding());
}

TEST_F(ThingDeskTest, PlacesOnTheGround) {
    desk.place(kCities.place(0, 0, {120, 7, 130}), kCities.at(0, 0), {.shape = things::Shape::Cone});
    frame({});
    frame({});
    ASSERT_EQ(client.asked.size(), 1U);
    const auto& placed = std::get<things::PlaceThing>(client.asked[0]);
    EXPECT_EQ(placed.form.shape, things::Shape::Cone);
    const auto middle = things::CityFrame{kCities.at(0, 0)}.on_ground(120, 130, 7.5F);
    EXPECT_LT(metres_between(things::CityFrame{kCities.at(0, 0)}.world(placed.pose.place.metres()), middle), 0.005F);
    EXPECT_EQ(desk.moment().own.size(), 1U);
}

TEST_F(ThingDeskTest, PaintsAndRemoves) {
    desk.reform(kBox, [](auto& form) { form.color = 5; });
    desk.reform(kBox, [](auto&) {});
    desk.remove(kBox);
    desk.remove(ThingId{77});
    frame({});
    ASSERT_EQ(client.asked.size(), 2U) << "only what changes something";
    EXPECT_EQ(std::get<things::ChangeThing>(client.asked[0]).form.color, 5U);
    EXPECT_EQ(std::get<things::RemoveThing>(client.asked[1]).thing, kBox);
    EXPECT_EQ(box_x(), -1.0F);
}

TEST_F(ThingDeskTest, WhatLiesOnTheGroundFollowsIt) {
    // It climbs one metre for each metre to the east of 100.
    scene.ground = [](const wire::WorldPosition& place) {
        return std::optional{level(place, 1.5F + std::max(city.local(place).x - 100.5F, 0.0F))};
    };
    desk.take(kBox, GripWay::Move);
    frame({});
    frame(pinch(1, 0.0F));
    auto hand = pinch(1, 0.3F);
    hand.y += 0.04F;
    frame(hand);
    EXPECT_NEAR(box_x(), 103.0F, 0.02F);
    EXPECT_NEAR(box_y(), 4.0F, 0.02F) << "with its lowest corner on the ground";
    hand.y += 0.12F;
    frame(hand);
    EXPECT_GT(box_y(), 4.5F) << "now the hand lifts it";
}

TEST_F(ThingDeskTest, WhatHangsInTheAirStaysThere) {
    scene.ground = [](const wire::WorldPosition& place) { return std::optional{level(place, 0.0F)}; };
    desk.take(kBox, GripWay::Move);
    frame({});
    frame(pinch(1, 0.0F));
    frame(pinch(1, 0.1F));
    EXPECT_NEAR(box_y(), 2.0F, 0.01F);
    auto hand = pinch(1, 0.1F);
    hand.y -= 0.5F;
    frame(hand);
    EXPECT_NEAR(box_y(), 0.5F, 0.01F) << "the ground stops it";
}

}  // namespace
}  // namespace vw::client
