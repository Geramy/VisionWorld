#include <VWShared/Packets/Land/VWCityUsesPacket.hpp>

#include <VWShared/Land/CityGrid.hpp>
#include <VWShared/Packets/Land/VWCityUsesQuestionPacket.hpp>

#include "../Core/RoundTrip.hpp"

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <memory>

namespace vw::packets {
namespace {

const land::CityGrid kCities;

using namespace land;

TEST(VWCityUsesPacketTest, KeepsEveryCity) {
    auto uses = std::make_shared<CityUses>();
    for (std::int32_t i = 0; i < static_cast<std::int32_t>(CityUses::kMostCities); ++i) {
        uses->cities.push_back({.place = kCities.at(i % 40, i / 40),
                                .use = CityUse{static_cast<std::uint8_t>(i % 4)}});
    }
    const VWCityUsesPacket packet{7, uses};
    const auto parsed = round_trip(packet);
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->request(), 7U);
    EXPECT_EQ(*parsed->uses(), *uses);
    EXPECT_LT(packet.to_frame().size(), 25'000U);
}

TEST(VWCityUsesPacketTest, RefusesWhatMakesNoSense) {
    const CityUses fine{.cities = {{.place = kCities.at(3, 4), .use = CityUse::Owned}}};
    auto unknown = fine;
    unknown.cities.back().use = CityUse{9};
    auto nowhere = fine;
    nowhere.cities.back().place = {};
    auto too_many = fine;
    too_many.cities.resize(CityUses::kMostCities + 1, fine.cities.back());
    const VWCityUsesPacket packet{1, std::make_shared<CityUses>(fine)};
    EXPECT_TRUE(round_trip(packet));
    EXPECT_TRUE(round_trip(VWCityUsesPacket{1, std::make_shared<CityUses>()}));
    EXPECT_FALSE(round_trip(VWCityUsesPacket{1, std::make_shared<CityUses>(unknown)}));
    EXPECT_FALSE(round_trip(VWCityUsesPacket{1, std::make_shared<CityUses>(nowhere)}));
    EXPECT_FALSE(round_trip(VWCityUsesPacket{1, std::make_shared<CityUses>(too_many)}));
    expect_harmless(packet);
}

TEST(VWCityUsesPacketTest, AsksAboutTheSurroundingsOfAPlace) {
    const auto around = kCities.place(5, -6, {1, 2, 3});
    const auto parsed = round_trip(VWCityUsesQuestionPacket{7, around, CityUses::kMostMetres});
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->request(), 7U);
    EXPECT_EQ(parsed->around(), around);
    EXPECT_EQ(parsed->metres(), CityUses::kMostMetres);
    EXPECT_FALSE(round_trip(VWCityUsesQuestionPacket{7, around, CityUses::kMostMetres + 1}));
    EXPECT_FALSE(round_trip(VWCityUsesQuestionPacket{7, {}, 100}));
}

}  // namespace
}  // namespace vw::packets
