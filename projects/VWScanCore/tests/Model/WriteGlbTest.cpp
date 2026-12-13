#include <VWScanCore/Model/WriteGlb.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstring>
#include <limits>
#include <string>

namespace vw::scan {
namespace {

ModelLevel triangle() {
    ModelLevel level;
    level.points = {{0.0F, 0.0F, 0.0F}, {1.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F}};
    level.normals.assign(3, {0.0F, 0.0F, 1.0F});
    level.picture_places = {{0.0F, 1.0F}, {1.0F, 1.0F}, {0.0F, 0.0F}};
    level.corners = {0, 1, 2};
    level.color_picture.assign(5, std::byte{0xFF});
    return level;
}

std::uint32_t word_at(const ByteBuffer& file, std::size_t at) {
    std::uint32_t word = 0;
    std::memcpy(&word, file.data() + at, sizeof word);
    return word;
}

TEST(WriteGlbTest, WritesBothPartsWithTheirSizes) {
    const std::array levels{triangle(), triangle()};
    const auto file = write_glb(levels);
    ASSERT_TRUE(file);
    EXPECT_EQ(word_at(*file, 0), 0x46546C67U);
    EXPECT_EQ(word_at(*file, 8), file->size());
    const std::size_t text_size = word_at(*file, 12);
    EXPECT_EQ(text_size % 4, 0U);
    EXPECT_EQ(28 + text_size + word_at(*file, 20 + text_size), file->size());
    const std::string text(reinterpret_cast<const char*>(file->data() + 20), text_size);
    EXPECT_NE(text.find("\"name\":\"Thing\""), std::string::npos);
    EXPECT_NE(text.find("\"name\":\"Thing_LOD1\""), std::string::npos);
    EXPECT_NE(text.find("image/jpeg"), std::string::npos);
    EXPECT_NE(text.find("\"max\":[1,1,0]"), std::string::npos);
}

TEST(WriteGlbTest, RefusesWhatDoesNotFitTogether) {
    EXPECT_FALSE(write_glb({}));
    ModelLevel level = triangle();
    level.corners[1] = 3;
    EXPECT_FALSE(write_glb({&level, 1}));
    level = triangle();
    level.normals.pop_back();
    EXPECT_FALSE(write_glb({&level, 1}));
    level = triangle();
    level.points[2].x = std::numeric_limits<float>::quiet_NaN();
    EXPECT_FALSE(write_glb({&level, 1}));
}

}  // namespace
}  // namespace vw::scan
