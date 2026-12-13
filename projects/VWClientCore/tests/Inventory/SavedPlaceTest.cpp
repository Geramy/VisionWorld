#include <VWClientCore/Inventory/SavedPlace.hpp>

#include "../World/Cities.hpp"

#include <VWSchemas/inventory/PlaceMark_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>

#include <gtest/gtest.h>

#include <array>
#include <bit>
#include <cstdint>

namespace vw::client {
namespace {

ByteBuffer flat_mark(std::int32_t column, std::int32_t row, float x, float y, float z) {
    ByteBuffer bytes;
    packets::StructPayload<std::array<std::uint32_t, 6>>::append(
        {std::bit_cast<std::uint32_t>(column), std::bit_cast<std::uint32_t>(row), std::bit_cast<std::uint32_t>(x),
         std::bit_cast<std::uint32_t>(y), std::bit_cast<std::uint32_t>(z), 0},
        bytes);
    return bytes;
}

TEST(SavedPlaceTest, GivesBackThePlace) {
    const auto place = kCities.place(3, -4, {100, 7, 20});
    ByteBuffer bytes;
    packets::StructPayload<wire::PlaceMark>::append({place, 1.0F}, bytes);
    EXPECT_EQ(SavedPlace::in(bytes), place);
    bytes.pop_back();
    EXPECT_FALSE(SavedPlace::in(bytes));
    EXPECT_FALSE(SavedPlace::in({}));
}

TEST(SavedPlaceTest, FindsWhatWasSavedInTheFlatWorld) {
    const auto start = SavedPlace::in(flat_mark(0, 0, 512, 3, 512));
    ASSERT_TRUE(start);
    EXPECT_TRUE(is_at(at_height(*start, 0.0F), {-54'139'112'215, 42'923'002'193, 64'285'430'669})) << "27.0539 north, 40.103 west";
    EXPECT_NEAR(height_of(*start), 3.0F, 0.001F);
    const auto beside = SavedPlace::in(flat_mark(1, -1, 512, 3, 512));
    ASSERT_TRUE(beside);
    const auto way = offset_between(*start, *beside);
    EXPECT_NEAR(way.x(), 1024.0F, 0.1F);
    EXPECT_NEAR(way.z(), -1024.0F, 0.1F);
    EXPECT_FALSE(SavedPlace::in(flat_mark(1'000'000, 0, 0, 0, 0)));
}

}  // namespace
}  // namespace vw::client
