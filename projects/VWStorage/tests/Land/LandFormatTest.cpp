#include <VWStorage/Land/LandFormat.hpp>

#include <gtest/gtest.h>

namespace vw::storage {
namespace {

TEST(LandFormatTest, TilesComeBackAsTheyWere) {
    const auto shape = land::TileSet::rectangle({3, 5}, 7, 9) | land::TileSet::city_edge();
    const auto bytes = LandFormat::bytes_of(shape);
    EXPECT_EQ(bytes.size(), LandFormat::kTileBytes);
    EXPECT_EQ(LandFormat::tiles_of(bytes), shape);
}

TEST(LandFormatTest, TilesLieInTheBytesAsWrittenDown) {
    const auto bytes = LandFormat::bytes_of(land::TileSet::rectangle({9, 2}, 1, 1));
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        // Row 2 of 8 bytes each, and tile 9 is bit 1 of the second byte.
        EXPECT_EQ(std::to_integer<int>(bytes[i]), i == 2 * 8 + 1 ? 0b10 : 0) << i;
    }
}

TEST(LandFormatTest, SubjectsComeBackAsTheyWere) {
    const GroupId group{0xFFFF'0000'0000'0001U};
    for (const land::Subject& subject :
         {land::Subject{PersonId{7}}, land::Subject{land::GroupMembers{group, std::nullopt}},
          land::Subject{land::GroupMembers{group, land::RoleId::Head}},
          land::Subject{land::OwnersFriends{}}, land::Subject{land::Neighbours{AreaId{9}}},
          land::Subject{land::Everyone{}}}) {
        EXPECT_EQ(LandFormat::subject_of(LandFormat::row_of(subject)), subject)
            << subject.index();
    }
}

}  // namespace
}  // namespace vw::storage
