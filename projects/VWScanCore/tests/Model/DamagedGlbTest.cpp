#include <VWScanCore/Model/GlbReader.hpp>
#include <VWScanCore/Model/WriteGlb.hpp>

#include "TestGlb.hpp"
#include "TestThing.hpp"

#include <gtest/gtest.h>

#include <array>
#include <random>
#include <string>
#include <utility>

namespace vw::scan {
namespace {

ByteBuffer good_file() {
    std::array levels{small_triangle(), small_triangle()};
    levels[1].normal_picture = png_head();
    return *write_glb(levels);
}

TEST(DamagedGlbTest, RefusesPlacesOutsideTheFile) {
    const std::array<std::pair<std::string, std::string>, 12> changes{{
        {"\"byteOffset\":0", "\"byteOffset\":9223372036854775807"},
        {"\"byteOffset\":0", "\"byteOffset\":-4"},
        {"\"byteOffset\":0", "\"byteOffset\":1e30"},
        {"\"byteLength\":36", "\"byteLength\":4294967295"},
        {"\"byteLength\":36", "\"byteLength\":35"},
        {"\"byteLength\":36", "\"byteStride\":8,\"byteLength\":36"},
        {"\"count\":3", "\"count\":4"},
        {"\"count\":3", "\"count\":0"},
        {"\"bufferView\":0", "\"bufferView\":99"},
        {"\"nodes\":[0,1]", "\"nodes\":[0,0]"},
        {"\"mesh\":0", "\"mesh\":0,\"children\":[0]"},
        {"\"mesh\":0", "\"mesh\":0,\"matrix\":[1,2,3]"},
    }};
    for (const auto& [from, to] : changes) {
        const ByteBuffer file = with_text(good_file(), from, to);
        ASSERT_FALSE(file.empty()) << from;
        EXPECT_EQ(GlbReader::read(file).trouble, ModelTrouble::kDamaged) << to;
    }
}

TEST(DamagedGlbTest, RefusesHugeCountsBeforeItTakesMemory) {
    EXPECT_EQ(GlbReader::read(with_text(good_file(), "\"count\":3", "\"count\":4000000000")).trouble,
              ModelTrouble::kTooManyTriangles);
}

TEST(DamagedGlbTest, LongChainsAndDeepListsDoNotOverflow) {
    std::string nodes;
    for (int i = 1; i < 20'000; ++i) {
        nodes += "{\"children\":[" + std::to_string(i) + "]},";
    }
    const std::string chain = R"({"scenes":[{"nodes":[0]}],"nodes":[)" + nodes + "{}]}";
    EXPECT_EQ(GlbReader::read(glb_of(chain, {})).trouble, ModelTrouble::kNothingInside);
    const std::string deep = std::string(100'000, '[') + std::string(100'000, ']');
    EXPECT_EQ(GlbReader::read(glb_of(R"({"extras":)" + deep + "}", {})).trouble, ModelTrouble::kDamaged);
}

TEST(DamagedGlbTest, SurvivesEveryShorterFile) {
    const ByteBuffer file = good_file();
    for (std::size_t length = 0; length < file.size(); ++length) {
        const ByteBuffer shorter(file.begin(), file.begin() + static_cast<std::ptrdiff_t>(length));
        EXPECT_NE(GlbReader::read(shorter).trouble, ModelTrouble::kNone) << length;
    }
}

TEST(DamagedGlbTest, SurvivesChangedBytes) {
    const ByteBuffer file = good_file();
    std::mt19937 random(7);
    int good = 0;
    for (int round = 0; round < 3'000; ++round) {
        ByteBuffer changed = file;
        for (int i = 0; i <= round % 4; ++i) {
            changed[random() % changed.size()] = static_cast<std::byte>(random() % 256);
        }
        const ModelReading read = GlbReader::read(changed);
        good += read.trouble == ModelTrouble::kNone ? 1 : 0;
        EXPECT_EQ(read.model.levels.empty(), read.trouble != ModelTrouble::kNone);
        for (const Model::Level& level : read.model.levels) {
            for (const std::uint32_t corner : level.corners) {
                ASSERT_LT(corner, level.points.size());
            }
        }
    }
    EXPECT_GT(good, 0);
    EXPECT_LT(good, 3'000);
}

}  // namespace
}  // namespace vw::scan
