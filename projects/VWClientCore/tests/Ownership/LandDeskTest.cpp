#include <VWClientCore/Ownership/LandDesk.hpp>
#include <VWClientCore/World/KnownCommunity.hpp>

#include <gtest/gtest.h>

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

const wire::WorldPosition kPlace{2, 5, wire::Vec3{40, 0, 8}};

class LandDeskTest : public ::testing::Test {
protected:
    void exchange() { link.exchange_with(client); }

    LandLink link;
    Client client;
    std::vector<std::pair<land::LandRequest, std::optional<land::Refusal>>> outcomes;
    LandDesk desk{link, [this](const auto& request, const auto& refusal) {
                      outcomes.emplace_back(request, refusal);
                  }};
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

TEST_F(LandDeskTest, SaysWhatBecameOfEachRequest) {
    const land::LandRequest claim = land::ClaimCity{.place = {2, 5}, .name = "Harbour"};
    const land::LandRequest road = land::SetRoad{.area = AreaId{9}, .is_road = true};
    desk.request(claim);
    exchange();
    const auto first = client.last;
    desk.request(road);
    exchange();
    client.all.land(packets::VWLandAnswerPacket::refused(client.last, land::Refusal::NotYours));
    client.all.land(packets::VWLandAnswerPacket::done(first, 9));
    exchange();
    desk.take_answers();
    ASSERT_EQ(outcomes.size(), 2U);
    EXPECT_EQ(outcomes[0].first, road);
    EXPECT_EQ(outcomes[0].second, land::Refusal::NotYours);
    EXPECT_EQ(outcomes[1].first, claim);
    EXPECT_FALSE(outcomes[1].second);
}

TEST_F(LandDeskTest, RefusesWhenTooMuchWaits) {
    const land::LandRequest road = land::SetRoad{.area = AreaId{9}, .is_road = true};
    while (outcomes.empty()) {
        desk.request(road);
    }
    EXPECT_EQ(outcomes.front().second, land::Refusal::Busy);
}

}  // namespace
}  // namespace vw::client
