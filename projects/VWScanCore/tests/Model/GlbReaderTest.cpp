#include <VWScanCore/Model/GlbReader.hpp>
#include <VWScanCore/Model/ModelFormats.hpp>
#include <VWScanCore/Model/WriteGlb.hpp>

#include "TestGlb.hpp"
#include "TestThing.hpp"

#include <gtest/gtest.h>

#include <array>
#include <string>

namespace vw::scan {
namespace {

using avatar::Vector3;

void expect_near(const Vector3& a, const Vector3& b) {
    EXPECT_NEAR(a.x, b.x, 1e-5F);
    EXPECT_NEAR(a.y, b.y, 1e-5F);
    EXPECT_NEAR(a.z, b.z, 1e-5F);
}

ByteBuffer one_triangle() { return *write_glb(std::array{small_triangle()}); }

TEST(GlbReaderTest, GivesBackWhatWasWritten) {
    std::array levels{small_triangle(), small_triangle()};
    levels[1].points[1].x = 2.5F;
    levels[1].normal_picture = png_head();
    const ModelReading read = GlbReader::read(*write_glb(levels));
    ASSERT_EQ(read.trouble, ModelTrouble::kNone);
    ASSERT_EQ(read.model.levels.size(), 2U);
    for (std::size_t i = 0; i < 2; ++i) {
        EXPECT_EQ(read.model.levels[i].points, levels[i].points);
        EXPECT_EQ(read.model.levels[i].normals, levels[i].normals);
        EXPECT_EQ(read.model.levels[i].picture_places, levels[i].picture_places);
        EXPECT_EQ(read.model.levels[i].corners, levels[i].corners);
        ASSERT_EQ(read.model.levels[i].parts.size(), 1U);
        const auto& material = read.model.materials[read.model.levels[i].parts[0].material];
        EXPECT_EQ(read.model.pictures[material.color_picture.value()], levels[i].color_picture);
        EXPECT_EQ(material.normal_picture.has_value(), i == 1);
    }
}

TEST(GlbReaderTest, PutsPartsWhereTheFileWantsThem) {
    // A quarter turn about y, doubled in x, inside a place 5 m up.
    const ByteBuffer file = with_text(
        one_triangle(), "\"nodes\":[{\"name\":\"Thing\",\"mesh\":0}]",
        "\"nodes\":[{\"translation\":[0,5,0],\"children\":[1]},"
        "{\"mesh\":0,\"rotation\":[0,0.70710678,0,0.70710678],\"scale\":[2,1,1]}]");
    const ModelReading read = GlbReader::read(file);
    ASSERT_EQ(read.trouble, ModelTrouble::kNone);
    expect_near(read.model.levels[0].points[1], {0.0F, 5.0F, -2.0F});
    expect_near(read.model.levels[0].normals[0], {1.0F, 0.0F, 0.0F});
}

TEST(GlbReaderTest, KeepsTheOutsideOfMirroredParts) {
    const ModelReading read = GlbReader::read(with_text(one_triangle(), "\"name\":\"Thing\",\"mesh\":0}]",
                                               "\"mesh\":0,\"scale\":[-1,1,1]}]"));
    ASSERT_EQ(read.trouble, ModelTrouble::kNone);
    EXPECT_EQ(read.model.levels[0].corners, (std::vector<std::uint32_t>{0, 2, 1}));
    expect_near(read.model.levels[0].normals[0], {0.0F, 0.0F, 1.0F});
}

TEST(GlbReaderTest, KeepsToTheLimits) {
    const std::array levels{small_triangle(), small_triangle()};
    const ByteBuffer file = *write_glb(levels);
    EXPECT_EQ(GlbReader::read(file, {.file_bytes = file.size() - 1}).trouble, ModelTrouble::kFileTooLarge);
    EXPECT_EQ(GlbReader::read(file, {.triangles = 1}).trouble, ModelTrouble::kTooManyTriangles);
    EXPECT_EQ(GlbReader::read(file, {.levels = 1}).trouble, ModelTrouble::kTooManyLevels);
    EXPECT_EQ(GlbReader::read(file, {.picture_side = 0x3F}).trouble, ModelTrouble::kPictureTooLarge);
    EXPECT_EQ(GlbReader::read(file, {.longest_side_metres = 0.5F}).trouble, ModelTrouble::kTooWide);
    EXPECT_EQ(GlbReader::read(file, {.triangles = 2, .levels = 2, .picture_side = 0x40}).trouble, ModelTrouble::kNone);
}

TEST(GlbReaderTest, OpensNothingOutsideTheFile) {
    EXPECT_EQ(GlbReader::read(with_text(one_triangle(), "\"buffers\":[{", "\"buffers\":[{\"uri\":\"/etc/hosts\",")).trouble,
              ModelTrouble::kNeedsOtherFiles);
    const ModelReading read = GlbReader::read(with_text(
        one_triangle(), "\"images\":[{", "\"images\":[{\"uri\":\"https://example.org/a.png\","));
    EXPECT_EQ(read.trouble, ModelTrouble::kNone);
    EXPECT_EQ(read.model.missing_pictures, 1U);
    EXPECT_TRUE(read.model.pictures.empty());
}

TEST(GlbReaderTest, TakesSeveralMaterialsAndColorsWithoutAPicture) {
    const std::string from = "\"primitives\":[{\"attributes\":{\"POSITION\":0,\"NORMAL\":1,\"TEXCOORD_0\":2},"
                             "\"indices\":3,\"material\":0}]";
    const std::string part = "{\"attributes\":{\"POSITION\":0,\"NORMAL\":1},\"indices\":3,\"material\":";
    auto file = with_text(one_triangle(), from, "\"primitives\":[" + part + "1}," + part + "0}," + part + "1}]");
    file = with_text(file, "\"materials\":[",
                     "\"materials\":[{\"alphaMode\":\"BLEND\",\"pbrMetallicRoughness\":"
                     "{\"baseColorFactor\":[0.5,0.25,0,0.5]}},");
    const ModelReading read = GlbReader::read(file);
    ASSERT_EQ(read.trouble, ModelTrouble::kNone);
    const auto& level = read.model.levels[0];
    ASSERT_EQ(level.parts.size(), 2U);
    EXPECT_EQ(level.parts[0].corner_count, 6U);
    EXPECT_EQ(level.parts[1].first_corner, 6U);
    const auto& see_through = read.model.materials[level.parts[1].material];
    EXPECT_TRUE(see_through.is_see_through);
    EXPECT_EQ(see_through.color, (std::array{0.5F, 0.25F, 0.0F, 0.5F}));
}

TEST(GlbReaderTest, WorksOutTheLightWhereTheFileSaysNothing) {
    const ModelReading read = GlbReader::read(with_text(one_triangle(), "\"NORMAL\":1,", ""));
    ASSERT_EQ(read.trouble, ModelTrouble::kNone);
    ASSERT_EQ(read.model.levels[0].normals.size(), 3U);
    expect_near(read.model.levels[0].normals[2], {0.0F, 0.0F, 1.0F});
}

TEST(GlbReaderTest, LeavesBonesOutAndSaysSo) {
    const ModelReading read =
        GlbReader::read(with_text(one_triangle(), "\"mesh\":0}", "\"mesh\":0,\"skin\":0}"));
    EXPECT_EQ(read.trouble, ModelTrouble::kNone);
    EXPECT_TRUE(read.model.has_skeleton);
}

TEST(GlbReaderTest, SaysWhatToDoAboutCompression) {
    const auto needing = [](const std::string& extension) {
        return GlbReader::read(with_text(one_triangle(), "{\"asset\"",
                                         "{\"extensionsRequired\":[\"" + extension + "\"],\"asset\""))
            .trouble;
    };
    EXPECT_EQ(needing("KHR_draco_mesh_compression"), ModelTrouble::kPacked);
    EXPECT_EQ(needing("KHR_something_new"), ModelTrouble::kNotSupported);
    EXPECT_EQ(needing("KHR_materials_unlit"), ModelTrouble::kNone);
}

TEST(GlbReaderTest, HasWordsForEveryTrouble) {
    EXPECT_EQ(ModelFormats::read(bytes_of("not a model at all"), "glb").trouble, ModelTrouble::kNotKnown);
    for (auto trouble = ModelTrouble::kNone; trouble <= ModelTrouble::kNotSupported;
         trouble = static_cast<ModelTrouble>(static_cast<int>(trouble) + 1)) {
        EXPECT_FALSE(words_for(trouble).empty());
    }
}

}  // namespace
}  // namespace vw::scan
