#include <VWScanCore/Model/ReadGlb.hpp>
#include <VWScanCore/Model/WriteGlb.hpp>

#include "TestGlb.hpp"
#include "TestThing.hpp"

#include <gtest/gtest.h>

#include <array>

namespace vw::scan {
namespace {

using avatar::Vector3;

void expect_near(const Vector3& a, const Vector3& b) {
    EXPECT_NEAR(a.x, b.x, 1e-5F);
    EXPECT_NEAR(a.y, b.y, 1e-5F);
    EXPECT_NEAR(a.z, b.z, 1e-5F);
}

ByteBuffer one_triangle() { return *write_glb(std::array{small_triangle()}); }

TEST(ReadGlbTest, GivesBackWhatWasWritten) {
    std::array levels{small_triangle(), small_triangle()};
    levels[1].points[1].x = 2.5F;
    levels[1].normal_picture = png_head();
    const GlbReading read = read_glb(*write_glb(levels));
    ASSERT_EQ(read.trouble, GlbTrouble::kNone);
    ASSERT_EQ(read.levels.size(), 2U);
    for (std::size_t i = 0; i < 2; ++i) {
        EXPECT_EQ(read.levels[i].points, levels[i].points);
        EXPECT_EQ(read.levels[i].normals, levels[i].normals);
        EXPECT_EQ(read.levels[i].picture_places, levels[i].picture_places);
        EXPECT_EQ(read.levels[i].corners, levels[i].corners);
        EXPECT_EQ(read.levels[i].color_picture, levels[i].color_picture);
        EXPECT_EQ(read.levels[i].normal_picture, levels[i].normal_picture);
    }
}

TEST(ReadGlbTest, PutsPartsWhereTheFileWantsThem) {
    // A quarter turn about y, doubled in x, inside a place 5 m up.
    const ByteBuffer file = with_text(
        one_triangle(), "\"nodes\":[{\"name\":\"Thing\",\"mesh\":0}]",
        "\"nodes\":[{\"translation\":[0,5,0],\"children\":[1]},"
        "{\"mesh\":0,\"rotation\":[0,0.70710678,0,0.70710678],\"scale\":[2,1,1]}]");
    const GlbReading read = read_glb(file);
    ASSERT_EQ(read.trouble, GlbTrouble::kNone);
    expect_near(read.levels[0].points[1], {0.0F, 5.0F, -2.0F});
    expect_near(read.levels[0].normals[0], {1.0F, 0.0F, 0.0F});
}

TEST(ReadGlbTest, KeepsTheOutsideOfMirroredParts) {
    const GlbReading read = read_glb(with_text(one_triangle(), "\"name\":\"Thing\",\"mesh\":0}]",
                                               "\"mesh\":0,\"scale\":[-1,1,1]}]"));
    ASSERT_EQ(read.trouble, GlbTrouble::kNone);
    EXPECT_EQ(read.levels[0].corners, (std::vector<std::uint32_t>{0, 2, 1}));
    expect_near(read.levels[0].normals[0], {0.0F, 0.0F, 1.0F});
}

TEST(ReadGlbTest, KeepsToTheLimits) {
    const std::array levels{small_triangle(), small_triangle()};
    const ByteBuffer file = *write_glb(levels);
    EXPECT_EQ(read_glb(file, {.file_bytes = file.size() - 1}).trouble, GlbTrouble::kFileTooLarge);
    EXPECT_EQ(read_glb(file, {.triangles = 1}).trouble, GlbTrouble::kTooManyTriangles);
    EXPECT_EQ(read_glb(file, {.levels = 1}).trouble, GlbTrouble::kTooManyLevels);
    EXPECT_EQ(read_glb(file, {.picture_side = 0x3F}).trouble, GlbTrouble::kPictureTooLarge);
    EXPECT_EQ(read_glb(file, {.longest_side_metres = 0.5F}).trouble, GlbTrouble::kTooWide);
    EXPECT_EQ(read_glb(file, {.triangles = 2, .levels = 2, .picture_side = 0x40}).trouble, GlbTrouble::kNone);
}

TEST(ReadGlbTest, OpensNothingOutsideTheFile) {
    EXPECT_EQ(read_glb(with_text(one_triangle(), "\"buffers\":[{", "\"buffers\":[{\"uri\":\"/etc/hosts\",")).trouble,
              GlbTrouble::kNeedsOtherFiles);
    EXPECT_EQ(read_glb(with_text(one_triangle(), "\"images\":[{",
                                 "\"images\":[{\"uri\":\"https://example.org/a.png\","))
                  .trouble,
              GlbTrouble::kNeedsOtherFiles);
}

TEST(ReadGlbTest, HasWordsForEveryTrouble) {
    EXPECT_EQ(words_for(read_glb(bytes_of("not a model at all")).trouble), "This is not a .glb file.");
    EXPECT_FALSE(words_for(GlbTrouble::kNotSupported).empty());
}

}  // namespace
}  // namespace vw::scan
