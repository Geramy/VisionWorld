#include "../World/Cities.hpp"

#include <VWClientCore/Ownership/LandDesk.hpp>
#include <VWClientCore/Ownership/RequestWords.hpp>
#include <VWClientCore/World/KnownCommunity.hpp>

#include <gtest/gtest.h>

#include <string>
#include <utility>
#include <vector>

namespace vw::client {
namespace {

/// Stands in for a WorldClient. The test plays the server.
struct Client {
    std::uint32_t ask(const auto& wish) { return last = all.land.request_for(wish).request(); }
    KnownCommunity& known() { return all; }

    KnownCommunity all;
    std::uint32_t last = 0;
};

const wire::WorldPosition kPlace = kCities.place(2, 5, {40, 0, 8});

class LandDeskTest : public ::testing::Test {
protected:
    void exchange() { link.exchange_with(client); }

    LandLink link;
    Client client;
    std::vector<std::string> told;
    LandDesk desk{link, [this](std::string words) { told.push_back(std::move(words)); }};
};

TEST_F(LandDeskTest, TakesTheAnswerToTheLastQuestionOnly) {
    desk.ask(kPlace);
    exchange();
    const auto first = client.last;
    desk.ask(kPlace);
    exchange();
    client.all.land(packets::VWLandFactsPacket{first, {.state = land::LandState::Road}});
    exchange();
    EXPECT_FALSE(desk.take_news());

    client.all.land(packets::VWLandFactsPacket{client.last, {.state = land::LandState::Closed}});
    exchange();
    const auto news = desk.take_news();
    ASSERT_TRUE(news);
    EXPECT_EQ(news->facts.state, land::LandState::Closed);
    EXPECT_FALSE(desk.take_news());
}

TEST_F(LandDeskTest, RoutesReadOnlyObservationWithoutTakingThePlayersQuestion) {
    desk.ask(kPlace);
    exchange();
    const auto ui = client.last;
    std::optional<land::LandState> observed;
    desk.observe(kPlace, [&](LandNews news) { observed = news.facts.state; });
    exchange();
    client.all.land(packets::VWLandFactsPacket{client.last, {.state = land::LandState::Closed}});
    exchange();
    EXPECT_FALSE(desk.take_news());
    EXPECT_EQ(observed, land::LandState::Closed);
    client.all.land(packets::VWLandFactsPacket{ui, {.state = land::LandState::Road}});
    exchange();
    const auto player = desk.take_news();
    ASSERT_TRUE(player);
    EXPECT_EQ(player->facts.state, land::LandState::Road);
}

TEST_F(LandDeskTest, SaysWhatBecameOfEachRequest) {
    const land::LandRequest claim = land::ClaimCity{.place = kCities.at(2, 5), .name = "Harbour"};
    const land::LandRequest road = land::SetRoad{.area = AreaId{9}, .is_road = true};
    desk.request(claim);
    exchange();
    const auto first = client.last;
    desk.request(road);
    exchange();
    client.all.land(packets::VWLandAnswerPacket::refused(client.last, land::Refusal::NotYours));
    client.all.land(packets::VWLandAnswerPacket::done(first, 9));
    exchange();
    desk.take_answers(0.1F);
    EXPECT_EQ(told, (std::vector{what_became_of(road, land::Refusal::NotYours),
                                 what_became_of(claim, std::nullopt)}));
}

TEST_F(LandDeskTest, SaysOnceThatTheServerTakesLong) {
    const land::LandRequest road = land::SetRoad{.area = AreaId{9}, .is_road = true};
    desk.request(road);
    exchange();
    desk.take_answers(2.0F);
    EXPECT_TRUE(told.empty());
    for (int i = 0; i < 5; ++i) {
        desk.take_answers(2.0F);
    }
    EXPECT_EQ(told, std::vector<std::string>{"Still saving that."});
    client.all.land(packets::VWLandAnswerPacket::done(client.last, 9));
    exchange();
    desk.take_answers(2.0F);
    EXPECT_EQ(told.back(), what_became_of(road, std::nullopt));
}

TEST_F(LandDeskTest, RefusesWhenTooMuchWaits) {
    const land::LandRequest road = land::SetRoad{.area = AreaId{9}, .is_road = true};
    while (told.empty()) {
        desk.request(road);
    }
    EXPECT_EQ(told.front(), what_became_of(road, land::Refusal::Busy));
}

}  // namespace
}  // namespace vw::client
