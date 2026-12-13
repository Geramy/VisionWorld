#include <VWShared/Packets/Land/VWOwnLandPacket.hpp>

#include <VWShared/Land/CityGrid.hpp>
#include <VWShared/Packets/Core/FrameLimits.hpp>

#include "../Core/RoundTrip.hpp"

namespace vw::packets {
namespace {

const land::CityGrid kCities;

std::vector<land::OwnArea> parcels(std::size_t count) {
    return std::vector<land::OwnArea>(
        count, {.area = AreaId{5},
                .city = AreaId{4},
                .place = kCities.at(-7, 8),
                .group = GroupId{3},
                .tiles = land::TileSet::whole_city() - land::TileSet::rectangle({1, 2}, 3, 4)});
}

TEST(VWOwnLandPacketTest, KeepsCitiesAndParcels) {
    auto areas = parcels(1);
    areas.push_back({.area = AreaId{9},
                     .city = AreaId{9},
                     .place = kCities.at(1, 1),
                     .group = std::nullopt,
                     .tiles = land::TileSet::whole_city()});
    const auto parts = VWOwnLandPacket::parts_of(areas);
    ASSERT_EQ(parts.size(), 1U);
    const auto parsed = round_trip(parts.front());
    ASSERT_TRUE(parsed);
    EXPECT_TRUE(parsed->is_first());
    EXPECT_TRUE(parsed->is_last());
    EXPECT_EQ(parsed->areas(), areas);
    expect_harmless(parts.front());
}

TEST(VWOwnLandPacketTest, SaysThatThereIsNothing) {
    const auto parts = VWOwnLandPacket::parts_of({});
    ASSERT_EQ(parts.size(), 1U);
    EXPECT_TRUE(parts.front().is_first());
    EXPECT_TRUE(round_trip(parts.front())->is_last());
}

TEST(VWOwnLandPacketTest, CutsMuchLandIntoPartsThatFit) {
    const auto areas = parcels(250);
    const auto parts = VWOwnLandPacket::parts_of(areas);
    ASSERT_EQ(parts.size(), 3U);
    std::size_t count = 0;
    for (const auto& part : parts) {
        EXPECT_LE(part.to_frame().size(), kMaxReliableFrameBytes);
        EXPECT_EQ(part.is_first(), &part == &parts.front());
        EXPECT_EQ(part.is_last(), &part == &parts.back());
        count += part.areas().size();
    }
    EXPECT_EQ(count, areas.size());
}

}  // namespace
}  // namespace vw::packets
