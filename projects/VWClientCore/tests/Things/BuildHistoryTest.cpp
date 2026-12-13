#include <VWClientCore/Things/ThingDesk.hpp>

#include "../World/Cities.hpp"
#include "BuildersClient.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <variant>
#include <vector>

namespace vw::client {
namespace {

using things::Thing;

/// With a server that does all that it is asked, and shows it at once.
class BuildHistoryTest : public testing::Test {
protected:
    static constexpr ThingId kBox{3};

    void SetUp() override {
        client.all.land(packets::VWPlayerJoinedPacket{BuildersClient::kPlayer, "Ann",
                                                        BuildersClient::kPerson});
        shown = {box(BuildersClient::kPerson)};
        client.show(shown);
        frame();
    }

    static Thing box(PersonId owner) {
        return {.id = kBox, .pose = {.place = things::ThingPlace::at({100, 2, 94})}, .owner = owner};
    }
    void frame() {
        link.run(client);
        desk.update(claims, {.room = {}, .head = {}, .scene = {}}, 0.1F);
        link.run(client);
    }
    void serve() {
        frame();
        for (; served < client.asked.size(); ++served) {
            std::visit([this](const auto& deed) { store(deed); }, client.asked[served]);
        }
        client.show(shown);
        frame();
        frame();
    }
    void store(const things::PlaceThing& deed) {
        shown.push_back({.id = ThingId{++newest}, .form = deed.form, .pose = deed.pose,
                         .owner = BuildersClient::kPerson});
        client.answer(served, {}, newest);
    }
    void store(const things::ChangeThing& deed) {
        const auto found = std::ranges::find(shown, deed.thing, &Thing::id);
        ASSERT_NE(found, shown.end());
        found->form = deed.form;
        found->pose = deed.pose;
        client.answer(served, {});
    }
    void store(const things::RemoveThing& deed) {
        ASSERT_EQ(std::erase_if(shown, [&](const Thing& one) { return one.id == deed.thing; }), 1U);
        client.answer(served, {});
    }
    void paint(ThingId id, std::uint32_t color) {
        desk.reform(id, [color](auto& form) { form.color = color; });
        serve();
    }
    void take_back() {
        desk.take_back();
        serve();
        serve();
    }

    ThingsLink link;
    BuildersClient client;
    std::vector<Thing> shown;
    std::size_t served = 0;
    std::uint64_t newest = 100;
    std::vector<std::string> told;
    ThingDesk desk{link, [this](std::string words) { told.push_back(std::move(words)); }};
    PinchClaims claims;
};

TEST_F(BuildHistoryTest, TakesBackTheNewestFirst) {
    paint(kBox, 5);
    paint(kBox, 6);
    desk.place(kCities.place(0, 0, {120, 7, 130}), kCities.at(0, 0), {.shape = things::Shape::Cone});
    serve();
    ASSERT_EQ(shown.size(), 2U);

    take_back();
    ASSERT_EQ(shown.size(), 1U);
    EXPECT_EQ(shown[0].form.color, 6U);
    take_back();
    EXPECT_EQ(shown[0].form.color, 5U);
    take_back();
    EXPECT_EQ(shown[0], box(BuildersClient::kPerson));
    EXPECT_TRUE(told.empty());
    take_back();
    EXPECT_EQ(told.size(), 1U) << "nothing is left";
}

TEST_F(BuildHistoryTest, FollowsAThingThatComesBackAsANewOne) {
    paint(kBox, 5);
    desk.remove(kBox);
    serve();
    ASSERT_TRUE(shown.empty());
    // Both at once: the second has to wait for what the first brings back.
    desk.take_back();
    desk.take_back();
    serve();
    serve();
    serve();
    ASSERT_EQ(shown.size(), 1U);
    EXPECT_NE(shown[0].id, kBox);
    EXPECT_EQ(shown[0].form, things::ThingForm{});
    EXPECT_TRUE(told.empty());
}

TEST_F(BuildHistoryTest, LeavesAloneWhatSomeoneElseChangedSince) {
    paint(kBox, 5);
    shown[0].form.color = 9;
    client.show(shown);
    frame();
    const auto asked = client.asked.size();
    take_back();
    EXPECT_EQ(client.asked.size(), asked);
    EXPECT_EQ(told.size(), 1U);
}

TEST_F(BuildHistoryTest, LeavesThingsWithTheirOwners) {
    shown = {box(PersonId{51})};
    client.show(shown);
    frame();
    desk.remove(kBox);
    serve();
    take_back();
    EXPECT_TRUE(shown.empty());
    EXPECT_EQ(told.size(), 1U);
}

TEST_F(BuildHistoryTest, ForgetsWhatTheServerRefused) {
    desk.reform(kBox, [](auto& form) { form.color = 5; });
    frame();
    client.answer(0, land::Refusal::NotAllowedHere);
    served = 1;
    serve();
    take_back();
    EXPECT_EQ(client.asked.size(), 1U);
    EXPECT_EQ(told.size(), 2U);
}

}  // namespace
}  // namespace vw::client
