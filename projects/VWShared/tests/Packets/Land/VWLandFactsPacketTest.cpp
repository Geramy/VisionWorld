#include <VWShared/Packets/Land/VWLandFactsPacket.hpp>

#include <VWShared/Packets/Land/VWLandQuestionPacket.hpp>

#include "../Core/RoundTrip.hpp"

namespace vw::packets {
namespace {

TEST(VWLandFactsPacketTest, KeepsEveryValue) {
    land::LandOptions options;
    options.add(land::LandOption::Claim);
    options.add(land::LandOption::ManageRights);
    const land::LandFacts all{.city = {-3, 4},
                              .tile = {63, 62},
                              .area = AreaId{9},
                              .state = land::LandState::Closed,
                              .actions = {land::Action::Build},
                              .options = options,
                              .claim_refusal = land::Refusal::HasFreeCity};
    const auto parsed = round_trip(VWLandFactsPacket{5, all});
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->request(), 5U);
    EXPECT_EQ(parsed->facts(), all);
    EXPECT_FALSE(parsed->facts().options.contains(land::LandOption::Split));

    const land::LandFacts nothing{};
    EXPECT_EQ(round_trip(VWLandFactsPacket{6, nothing})->facts(), nothing);
    expect_harmless(VWLandFactsPacket{5, all});
}

TEST(VWLandFactsPacketTest, AsksAboutOneTile) {
    const auto parsed = round_trip(VWLandQuestionPacket{7, {-3, 4}, {1, 2}});
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->request(), 7U);
    EXPECT_EQ(parsed->city(), (land::CityPlace{-3, 4}));
    EXPECT_EQ(parsed->tile(), (land::Tile{1, 2}));
    EXPECT_FALSE(round_trip(VWLandQuestionPacket{7, {0, 0}, {0, 64}})) << "outside the city";
}

}  // namespace
}  // namespace vw::packets
