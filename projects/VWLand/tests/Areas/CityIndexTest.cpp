#include <VWLand/Areas/CityIndex.hpp>
#include <VWShared/Land/CityGrid.hpp>

#include <gtest/gtest.h>

#include <algorithm>

namespace vw::land {
namespace {

/// Countries of cities on both poles, on the equator and somewhere between.
const std::array kCountries{
    CityGrid{}, CityGrid{CityPlace::in(globe::LocalFrame::facing_north(globe::Place::above({0, 1, 0}, 0)))},
    CityGrid{CityPlace::in(globe::LocalFrame::facing_north(globe::Place::above({0, -1, 0}, 0)))},
    CityGrid{CityPlace::in(globe::LocalFrame::facing(
        globe::Place::above(globe::Vector{0.7, -0.4, 0.3}.normalized(), 0), {0.1, 0.9, 0.3}))}};

TEST(CityIndexTest, FindsTheCityUnderEveryPlace) {
    for (const auto& country : kCountries) {
        CityIndex index;
        for (auto row = -4; row <= 4; ++row) {
            for (auto column = -4; column <= 4; ++column) {
                // A gap in the middle.
                if (row != 0 || column != 0) {
                    index.put(country.at(column, row));
                }
            }
        }
        for (auto row = -4; row <= 4; ++row) {
            for (auto column = -4; column <= 4; ++column) {
                for (const auto metres : {avatar::Vector3{1, 0, 1}, avatar::Vector3{1'023, 900, 1},
                                          avatar::Vector3{512, -50, 1'023}}) {
                    const auto* site = index.at(country.place(column, row, metres));
                    if (row == 0 && column == 0) {
                        EXPECT_EQ(site, nullptr);
                    } else {
                        ASSERT_NE(site, nullptr) << column << ", " << row;
                        EXPECT_EQ(site->place, country.at(column, row));
                    }
                }
            }
        }
    }
}

TEST(CityIndexTest, TellsWhatIsNearWithTheNearestFirst) {
    const auto& country = kCountries.back();
    CityIndex index;
    for (auto column = 0; column < 200; ++column) {
        index.put(country.at(column, 0));
    }
    const auto here = country.place(20, 0, {500, 0, 512});
    const auto near = index.within(here, 2'100.0);
    ASSERT_EQ(near.size(), 5U);
    EXPECT_EQ(near.front()->place, country.at(20, 0));
    EXPECT_EQ(near[1]->place, country.at(19, 0)) << "twelve metres nearer than the one on the right";
    // So far that looking through all of them is quicker.
    EXPECT_EQ(index.within(here, 10'300.0).size(), 21U);
    EXPECT_EQ(index.within(here, 5.0e6).size(), 200U);
    EXPECT_TRUE(index.within(country.place(-9, 0, {1, 0, 1}), 3'000.0).empty());
}

TEST(CityIndexTest, ForgetsWhatIsRemoved) {
    const CityGrid country;
    CityIndex index;
    const auto& kept = index.put(country.at(0, 0));
    index.put(country.at(1, 0));
    EXPECT_EQ(&index.put(country.at(0, 0)), &kept) << "once is enough";
    index.remove(country.at(1, 0));
    index.remove(country.at(7, 7));
    EXPECT_EQ(index.at(country.place(1, 0, {500, 0, 500})), nullptr);
    EXPECT_EQ(index.at(country.place(0, 0, {500, 0, 500})), &kept);
    EXPECT_EQ(index.within(country.place(0, 0, {500, 0, 500}), 5'000.0).size(), 1U);
}

}  // namespace
}  // namespace vw::land
