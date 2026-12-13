#include <VWShared/Packets/Land/VWLandFactsPacket.hpp>

#include <VWShared/Land/CityGrid.hpp>
#include <VWShared/Packets/Land/VWLandQuestionPacket.hpp>

#include "../Core/RoundTrip.hpp"

namespace vw::packets {
namespace {

const land::CityGrid kCities;

TEST(VWLandFactsPacketTest, KeepsEveryValue) {
    land::LandOptions options;
    options.add(land::LandOption::Claim);
    options.add(land::LandOption::ManageRights);
    const land::LandFacts all{.city = kCities.at(-3, 4),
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

    const land::LandFacts nothing{.city = kCities.at(0, 0)};
    EXPECT_EQ(round_trip(VWLandFactsPacket{6, nothing})->facts(), nothing);
    expect_harmless(VWLandFactsPacket{5, all});
}

TEST(VWLandFactsPacketTest, AsksAboutOnePlace) {
    const auto place = kCities.place(-3, 4, {20, 300, 40});
    const auto parsed = round_trip(VWLandQuestionPacket{7, place});
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->request(), 7U);
    EXPECT_EQ(parsed->place(), place);
    EXPECT_FALSE(round_trip(VWLandQuestionPacket{7, {}})) << "the middle of the planet";
}

}  // namespace
}  // namespace vw::packets
