#include "HillyLand.hpp"

#include <VWClientCore/Land/LandArea.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <utility>

namespace vw::client {
namespace {

wire::WorldPosition place_in(double column, double row) {
    return position_of(globe::Place::above(HillyLand::piece(0, 0).direction_at({column, row}), 0.0));
}

TEST(LandAreaTest, KnowsTheLandOfThePiecesNextToItsOwn) {
    const auto land = HillyLand::chunks(2, 2);
    // Close to where four pieces meet, once on each side of it.
    for (const auto& [column, row] : {std::pair{127.0, 127.0}, {129.0, 127.0}, {127.0, 129.0}, {129.0, 129.0}}) {
        const Scene scene{place_in(column, row)};
        const LandArea area{land, scene, 0, 0};
        for (float x = -1.0F; x <= LandArea::kMetres + 1.0F; x += 1.7F) {
            for (float z = -1.0F; z <= LandArea::kMetres + 1.0F; z += 1.7F) {
                const auto place = scene.at({x, 0.0F, z});
                const auto expected = land.height_at(place);
                ASSERT_TRUE(expected);
                const auto found = area.height_at(x, 0.0F, z);
                ASSERT_TRUE(found) << column << " " << row << " " << x << " " << z;
                EXPECT_NEAR(*found, scene.from(at_height(place, *expected)).y(), 0.002F);
            }
        }
    }
}

TEST(LandAreaTest, KnowsNothingOfAPieceThatHasNotArrived) {
    const auto land = HillyLand::chunks(1, 1);
    const Scene scene{place_in(127, 60)};
    int known = 0;
    for (const std::int32_t column : {-1, 0}) {
        for (const std::int32_t row : {-1, 0}) {
            const LandArea area{land, scene, column, row};
            for (float x = 0.0F; x < LandArea::kMetres; x += 0.7F) {
                const auto at_x = static_cast<float>(column) * LandArea::kMetres + x;
                const auto at_z = static_cast<float>(row) * LandArea::kMetres + 3.0F;
                const auto is_known = area.height_at(at_x, 0.0F, at_z).has_value();
                known += is_known ? 1 : 0;
                EXPECT_TRUE(!is_known || land.height_at(scene.at({at_x, 0.0F, at_z})).has_value()) << at_x << " " << at_z;
            }
        }
    }
    EXPECT_GT(known, 10);
}

}  // namespace
}  // namespace vw::client
