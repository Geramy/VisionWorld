#include <VWClientCore/Things/ThingsLink.hpp>

#include "BuildersClient.hpp"

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using things::RemoveThing;

TEST(ThingsLinkTest, CarriesRequestsAndTheirAnswers) {
    ThingsLink link;
    BuildersClient client;
    const auto first = link.ask(RemoveThing{ThingId{1}});
    const auto second = link.ask(RemoveThing{ThingId{2}});
    link.run(client);
    ASSERT_EQ(client.asked.size(), 2U);
    client.all.land(packets::VWLandAnswerPacket::done(99, 0));
    client.answer(1, land::Refusal::NotYours);
    client.answer(0, {}, 7);
    link.run(client);

    const auto one = link.take_answer();
    const auto two = link.take_answer();
    ASSERT_TRUE(one && two);
    EXPECT_EQ(one->number, second);
    EXPECT_EQ(one->refusal, land::Refusal::NotYours);
    EXPECT_EQ(two->number, first);
    EXPECT_FALSE(two->refusal);
    EXPECT_EQ(two->made, ThingId{7});
    EXPECT_EQ(client.all.land.take_answers().size(), 1U) << "that of someone else stays";
}

TEST(ThingsLinkTest, TellsOnlyNews) {
    ThingsLink link;
    BuildersClient client;
    client.show({{.id = ThingId{3}}});
    link.run(client);
    const auto* around = link.take_around();
    ASSERT_NE(around, nullptr);
    EXPECT_EQ(around->squares.size(), 1U);
    link.run(client);
    EXPECT_EQ(link.take_around(), nullptr);
    link.begin_visit();
    around = link.take_around();
    ASSERT_NE(around, nullptr);
    EXPECT_TRUE(around->squares.empty());
}

}  // namespace
}  // namespace vw::client
