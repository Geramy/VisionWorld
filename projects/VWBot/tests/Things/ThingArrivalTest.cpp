#include <VWBot/Things/ThingArrival.hpp>

#include <gtest/gtest.h>

namespace vw::bot {
namespace {

packets::VWThingsPacket told(std::int32_t x, std::uint64_t first, std::uint64_t count) {
    packets::VWThingsPacket::News news{.square = {.x = x}, .starts_over = true};
    for (std::uint64_t i = 0; i < count; ++i) {
        news.things.push_back({.id = ThingId{first + i}});
    }
    return packets::VWThingsPacket{std::move(news)};
}

TEST(ThingArrivalTest, RemembersWhenTheLastThingCame) {
    client::KnownThings known;
    ThingArrival arrival;
    arrival.note(known, 0.1, 10);
    EXPECT_EQ(arrival.most(), 0U);

    known(told(0, 1, 3));
    arrival.note(known, 1.0, 300);
    known(told(1, 10, 2));
    arrival.note(known, 2.0, 500);
    arrival.note(known, 9.0, 900);

    EXPECT_EQ(arrival.most(), 5U);
    EXPECT_EQ(arrival.seconds(), 2.0);
    EXPECT_EQ(arrival.bytes(), 500U);
}

TEST(ThingArrivalTest, WhatIsTakenAwayLaterChangesNothing) {
    client::KnownThings known;
    ThingArrival arrival;
    known(told(0, 1, 3));
    arrival.note(known, 1.0, 300);
    known(told(0, 1, 1));
    arrival.note(known, 5.0, 600);
    EXPECT_EQ(arrival.most(), 3U);
    EXPECT_EQ(arrival.seconds(), 1.0);
}

}  // namespace
}  // namespace vw::bot
