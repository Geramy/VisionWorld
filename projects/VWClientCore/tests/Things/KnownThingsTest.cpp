#include <VWClientCore/Things/KnownThings.hpp>

#include "../World/Cities.hpp"

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using packets::VWThingsPacket;
using things::Thing;

const things::ThingSquare kHere{.city = kCities.at(1, 2), .x = 3, .z = 4};
const things::ThingSquare kThere{.city = kCities.at(1, 2), .x = 4, .z = 4};

Thing thing(std::uint64_t id, std::uint32_t color = 0) {
    return {.id = ThingId{id}, .form = {.color = color}};
}

TEST(KnownThingsTest, KeepsWhatTheServerTells) {
    KnownThings known;
    known(VWThingsPacket{{.square = kHere, .starts_over = true, .things = {thing(5), thing(2)}}});
    known(VWThingsPacket{{.square = kHere, .things = {thing(9)}}});
    const auto before = known.squares().at(kHere);
    EXPECT_EQ(*before, (std::vector{thing(2), thing(5), thing(9)}));

    known(VWThingsPacket{{.square = kHere, .things = {thing(5, 7)}, .gone = {ThingId{2}}}});

    EXPECT_EQ(*known.squares().at(kHere), (std::vector{thing(5, 7), thing(9)}));
    EXPECT_EQ(before->size(), 3U) << "a list that someone still draws stays as it is";
    ASSERT_NE(known.find(ThingId{5}), nullptr);
    EXPECT_EQ(known.find(ThingId{5})->form.color, 7U);
    EXPECT_EQ(known.find(ThingId{2}), nullptr);
    EXPECT_EQ(known.change_count(), 3U);
}

TEST(KnownThingsTest, AThingCanArriveBeforeItHasLeft) {
    KnownThings known;
    known(VWThingsPacket{{.square = kHere, .starts_over = true, .things = {thing(1)}}});
    known(VWThingsPacket{{.square = kThere, .things = {thing(1)}}});
    known(VWThingsPacket{{.square = kHere, .gone = {ThingId{1}}}});

    EXPECT_NE(known.find(ThingId{1}), nullptr);
    EXPECT_FALSE(known.squares().contains(kHere));
}

TEST(KnownThingsTest, KnowsWhatTheOwnersAreCalled) {
    KnownThings known;
    EXPECT_TRUE(known.owners()->empty());
    known(VWThingsPacket{{.square = kHere, .things = {thing(1)}, .owners = {{PersonId{4}, "Ada"}}}});
    const auto before = known.owners();
    known(VWThingsPacket{{.square = kHere, .things = {thing(2)}, .owners = {{PersonId{4}, "Ada"}}}});
    EXPECT_EQ(known.owners(), before) << "nothing new, so nothing is copied";
    known(VWThingsPacket{{.square = kHere, .things = {thing(2)}, .owners = {{PersonId{4}, "Eve"}}}});
    EXPECT_EQ(known.owners()->at(PersonId{4}), "Eve");
    EXPECT_EQ(before->at(PersonId{4}), "Ada");
}

TEST(KnownThingsTest, ForgetsASquareThatStartsOver) {
    KnownThings known;
    known(VWThingsPacket{{.square = kHere, .starts_over = true, .things = {thing(1)}}});
    known(VWThingsPacket{{.square = kHere, .starts_over = true}});

    EXPECT_TRUE(known.squares().empty());
}

}  // namespace
}  // namespace vw::client
