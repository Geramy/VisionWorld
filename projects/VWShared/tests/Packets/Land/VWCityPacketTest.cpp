#include <VWShared/Packets/Land/VWCityPacket.hpp>

#include <VWShared/Land/CityGrid.hpp>
#include <VWShared/Packets/Core/FrameLimits.hpp>

#include "../Core/RoundTrip.hpp"

#include <string>

namespace vw::packets {
namespace {

const land::CityGrid kCities;

using land::CityPlan;

/// `count` parcels of which each has an owner with a long name.
CityPlan plan_with(std::uint16_t count) {
    CityPlan plan{.place = kCities.at(3, -4), .city = AreaId{1}, .name = "City", .areas = {}, .owners = {},
                  .tiles = {}};
    for (std::uint16_t i = 0; i < count; ++i) {
        plan.owners.push_back({.who = i % 2 == 0 ? land::LandOwner{PersonId{i + 1U}}
                                                 : land::LandOwner{GroupId{i + 1U}},
                               .name = std::string(64, 'n')});
        plan.areas.push_back({.id = AreaId{i + 1U}, .owner = i, .is_road = i == 1});
    }
    if (count > 1) {
        plan.tiles.resize(land::Tile::kPerCity);
        for (std::size_t i = 0; i < plan.tiles.size(); ++i) {
            plan.tiles[i] = static_cast<std::uint16_t>(i % count);
        }
    }
    return plan;
}

std::optional<VWCityPacket> arrived(const CityPlan& plan) {
    return round_trip(VWCityPacket{std::make_shared<const CityPlan>(plan)});
}

TEST(VWCityPacketTest, KeepsWhoOwnsWhat) {
    auto plan = plan_with(3);
    plan.areas[2].owner = std::nullopt;
    const auto parsed = arrived(plan);
    ASSERT_TRUE(parsed);
    EXPECT_EQ(*parsed->plan(), plan);
    EXPECT_EQ(parsed->plan()->at({.x = 1, .z = 0}).id, AreaId{2});
    EXPECT_EQ(parsed->plan()->owner_of(plan.areas[2]), nullptr);
    expect_harmless(VWCityPacket{std::make_shared<const CityPlan>(plan)});
}

TEST(VWCityPacketTest, IsShortForAWholeCityAndForFreeLand) {
    const auto whole = plan_with(1);
    EXPECT_EQ(*arrived(whole)->plan(), whole);
    EXPECT_EQ(arrived(whole)->plan()->at({.x = 63, .z = 63}).id, AreaId{1});

    const CityPlan nobody{.place = kCities.at(5, 5), .city = {}, .name = {}, .areas = {}, .owners = {},
                          .tiles = {}};
    EXPECT_EQ(*arrived(nobody)->plan(), nobody);
    EXPECT_FALSE(arrived(nobody)->plan()->is_claimed());
    EXPECT_LT(VWCityPacket{std::make_shared<const CityPlan>(nobody)}.to_frame().size(), 96U);
}

TEST(VWCityPacketTest, LeavesNamesOutRatherThanNotFit) {
    const auto full = plan_with(CityPlan::kMaxAreas);
    const VWCityPacket packet{std::make_shared<const CityPlan>(full)};
    EXPECT_LE(packet.to_frame().size(), kMaxReliableFrameBytes);
    const auto parsed = round_trip(packet);
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->plan()->owners.front().name, full.owners.front().name);
    EXPECT_EQ(parsed->plan()->owners.back().name, "");
    EXPECT_EQ(parsed->plan()->owners.back().who, full.owners.back().who);
}

TEST(VWCityPacketTest, RejectsLandAndOwnersThatDoNotExist) {
    auto plan = plan_with(3);
    plan.tiles[7] = 3;
    EXPECT_FALSE(arrived(plan));
    plan = plan_with(3);
    plan.areas[0].owner = std::uint16_t{3};
    EXPECT_FALSE(arrived(plan));
    plan = plan_with(3);
    plan.tiles.pop_back();
    EXPECT_FALSE(arrived(plan));
}

}  // namespace
}  // namespace vw::packets
