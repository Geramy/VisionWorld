#include "RealPlanetTest.hpp"
#include "SmallPlan.hpp"

#include <VWNature/Planet/Places.hpp>
#include <VWNature/Planet/PlanFile.hpp>
#include <VWNature/Planet/Planet.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string>

namespace vw::nature {
namespace {

TEST(PlanetTest, PiecesMeetOnEveryLevel) {
    const Planet planet{PlanFile::write(SmallPlan::make())};
    for (const std::uint8_t level : {std::uint8_t{0}, std::uint8_t{6}, std::uint8_t{14}}) {
        const auto piece = globe::PieceId::containing(Places::direction_at(20.0, 45.0), level);
        const auto heights = planet.heights(piece);
        const auto& direction = piece.direction_at(128, 40);
        EXPECT_EQ(heights[40 * 129 + 128], static_cast<float>(planet.height(direction, piece.cell_metres())));
        for (const auto& beside : piece.neighbours()) {
            const auto there = planet.heights(beside);
            auto shared = 0;
            for (std::uint32_t i = 0; i < 129 * 129; ++i) {
                const auto corner = beside.direction_at(i % 129, i / 129);
                const auto spot = piece.spot_of(corner);
                if (!(spot.column > -0.5 && spot.column < 128.5 && spot.row > -0.5 && spot.row < 128.5)) {
                    continue;
                }
                const auto column = static_cast<std::uint32_t>(std::lround(spot.column));
                const auto row = static_cast<std::uint32_t>(std::lround(spot.row));
                // A hundredth of a millimetre.
                if ((piece.direction_at(column, row) - corner).length() < 1.0e-11) {
                    ++shared;
                    EXPECT_EQ(there[i], heights[row * 129 + column]);
                }
            }
            EXPECT_GE(shared, 129);
        }
    }
}

class SmallPlanetTest : public RealPlanetTest {
protected:
    void SetUp() override {}
};

TEST_F(SmallPlanetTest, IsTheSameOnEveryMachine) {
    const Planet planet{PlanFile::write(SmallPlan::make())};
    EXPECT_EQ(digest(planet.heights(piece_at(27.0, -40.0, 0))), 0x49DB'1D9C'F705'8300U);
    EXPECT_EQ(digest(planet.heights(piece_at(27.0, -40.0, 5))), 0x977C'541D'7E95'460EU);
    EXPECT_EQ(digest(planet.heights(piece_at(27.0, -40.0, 14))), 0x9940'805F'545C'6000U);
    EXPECT_EQ(digest(planet.heights(piece_at(90.0, 0.0, 8))), 0x0C78'9FAB'CFC7'64AEU);
}

TEST_F(RealPlanetTest, IsTheSameOnEveryMachine) {
    const Planet planet{plan_file()};
    EXPECT_EQ(planet.mark().check, 0x7946'2283'86D9'0368U);
    EXPECT_EQ(digest(planet.heights(piece_at(27.03, -39.91, 0))), 0xFBBC'AFBF'EC7F'3E46U);
    EXPECT_EQ(digest(planet.heights(piece_at(27.03, -39.91, 5))), 0x8586'6135'4261'B95BU);
    EXPECT_EQ(digest(planet.heights(piece_at(27.03, -39.91, 14))), 0x11DE'64D6'55A7'0085U);
    EXPECT_EQ(digest(planet.heights(piece_at(90.0, 0.0, 8))), 0xB271'F57F'AC43'73FFU);
}

TEST_F(RealPlanetTest, PolesAreOrdinaryGround) {
    const Planet planet{plan_file()};
    for (const auto north : {1.0, -1.0}) {
        const auto pole = planet.height({0.0, north, 0.0}, 1.0);
        for (auto i = 0; i < 36; ++i) {
            const auto beside = Places::direction_at(north * 89.99999, i * 10.0 - 180.0);
            EXPECT_NEAR(planet.height(beside, 1.0), pole, 1.5);
        }
    }
}

TEST_F(RealPlanetTest, PlacesLieWhereTheyShould) {
    const Planet planet{plan_file()};
    const auto places = Places::read(content(std::string{VW_NATURE_RESOURCES} + "/places.txt"));
    ASSERT_FALSE(places.empty());
    EXPECT_EQ(places.front().kind, Places::Kind::Start);
    for (const auto& place : places) {
        const auto height = planet.height(place.direction, 1'000.0);
        if (place.kind == Places::Kind::Sea) {
            EXPECT_LT(height, 0.0) << place.name;
        } else if (place.kind != Places::Kind::Start && place.kind != Places::Kind::Islands) {
            EXPECT_GT(height, 0.0) << place.name;
        }
    }
}

TEST(PlacesTest, SaysWhichLineIsWrong) {
    EXPECT_EQ(Places::read("# nothing\n\nsea\tA b\t-1.5\t12\n").front().name, "A b");
    try {
        static_cast<void>(Places::read("sea\tA\t1\t2\nsea\tB\t100\t2\n"));
        FAIL();
    } catch (const std::runtime_error& error) {
        EXPECT_EQ(std::string{error.what()}, "Line 2 of the places on the planet cannot be read.");
    }
}

}  // namespace
}  // namespace vw::nature
