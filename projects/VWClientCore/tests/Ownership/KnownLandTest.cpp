#include <VWClientCore/Ownership/KnownLand.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

TEST(KnownLandTest, AsksAboutThePlaceThatIsPointedAt) {
    KnownLand known;
    const auto question = known.request_for(wire::WorldPosition{2, -1, wire::Vec3{17, 5, 1000}});
    EXPECT_EQ(question.city(), (land::CityPlace{2, -1}));
    EXPECT_EQ(question.tile(), (land::Tile{1, 62}));

    EXPECT_FALSE(known.take_facts());
    known(packets::VWLandFactsPacket{question.request(), {.state = land::LandState::Road}});
    const auto facts = known.take_facts();
    ASSERT_TRUE(facts);
    EXPECT_EQ(facts->request(), question.request());
    EXPECT_FALSE(known.take_facts());
}

packets::VWCityPacket free_city(std::int32_t x, std::int32_t z) {
    land::CityPlan plan;
    plan.place = {x, z};
    return packets::VWCityPacket{std::make_shared<const land::CityPlan>(plan)};
}

TEST(KnownLandTest, OwnLandChangesOnceAllPartsAreThere) {
    KnownLand known;
    EXPECT_TRUE(known.own_land()->empty());
    const auto parts = packets::VWOwnLandPacket::parts_of(std::vector<land::OwnArea>(150));
    ASSERT_EQ(parts.size(), 2U);
    known(parts[0]);
    EXPECT_TRUE(known.own_land()->empty());
    EXPECT_EQ(known.own_land_change_count(), 0U);
    known(parts[1]);
    const auto taken = known.own_land();
    EXPECT_EQ(taken->size(), 150U);
    EXPECT_EQ(known.own_land_change_count(), 1U);

    known(packets::VWOwnLandPacket::parts_of({}).front());
    EXPECT_TRUE(known.own_land()->empty());
    EXPECT_EQ(taken->size(), 150U) << "what was taken stays";
}

TEST(KnownLandTest, ForgetsCitiesThatAreFarAway) {
    KnownLand known;
    known(free_city(0, 0));
    known(free_city(2, 1));
    EXPECT_NE(known.city_at({0, 0}), nullptr);
    known(free_city(3, 1));
    EXPECT_EQ(known.city_at({0, 0}), nullptr);
    EXPECT_NE(known.city_at({2, 1}), nullptr);
    EXPECT_EQ(known.city_change_count(), 3U);
}

TEST(KnownLandTest, KnowsWhoThePlayersAre) {
    KnownLand known;
    known(packets::VWWelcomePacket{PlayerId{1}, 30, {}, PersonId{7}});
    known(packets::VWPlayerJoinedPacket{PlayerId{2}, "Guest"});
    EXPECT_EQ(known.person_of(PlayerId{1}), PersonId{7});
    EXPECT_EQ(known.person_of(PlayerId{2}), std::nullopt) << "a guest";
    EXPECT_EQ(known.player_of(PersonId{7}), PlayerId{1});
    EXPECT_EQ(known.player_of(PersonId{8}), std::nullopt);
    EXPECT_EQ(known.player_of(PersonId{}), std::nullopt) << "guests cannot be told apart";
    known(packets::VWPlayerLeftPacket{PlayerId{1}});
    EXPECT_EQ(known.person_of(PlayerId{1}), std::nullopt);
}

TEST(KnownLandTest, AnswersAndClosedLandAreTakenOnce) {
    KnownLand known;
    EXPECT_EQ(known.request_for(land::JoinGroup{GroupId{1}}).request(), 1U);
    EXPECT_EQ(known.request_for(land::SetRoad{AreaId{1}, true}).request(), 2U);
    known(packets::VWLandAnswerPacket::done(1, 5));
    known(packets::VWLandAnswerPacket::refused(2, land::Refusal::Taken));
    EXPECT_EQ(known.take_answers().size(), 2U);
    EXPECT_TRUE(known.take_answers().empty());
    known(packets::VWEntryRefusedPacket{AreaId{4}});
    EXPECT_EQ(known.take_closed_land(), AreaId{4});
    EXPECT_EQ(known.take_closed_land(), std::nullopt);
}

}  // namespace
}  // namespace vw::client
