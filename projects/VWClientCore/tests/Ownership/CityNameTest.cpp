#include <VWClientCore/Ownership/CityName.hpp>

#include "../World/Cities.hpp"

#include <gtest/gtest.h>

namespace vw::client {
namespace {

TEST(CityNameTest, GoesIntoWhatThePlayerWants) {
    const land::LandRequest claim = land::ClaimCity{.place = kCities.at(3, 4), .name = {}};
    EXPECT_EQ(CityName::page_for(claim), "claim");
    EXPECT_EQ(CityName::put_in(claim, "Avalon"),
              land::LandRequest(land::ClaimCity{.place = kCities.at(3, 4), .name = "Avalon"}));

    const land::LandRequest rename = land::RenameCity{.area = AreaId{9}, .name = {}};
    EXPECT_EQ(CityName::page_for(rename), "rename");
    EXPECT_EQ(CityName::put_in(rename, "Avalon"),
              land::LandRequest(land::RenameCity{.area = AreaId{9}, .name = "Avalon"}));
}

}  // namespace
}  // namespace vw::client
