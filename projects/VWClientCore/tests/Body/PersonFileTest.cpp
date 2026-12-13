#include "PersonBytes.hpp"

#include <gtest/gtest.h>

#include <functional>
#include <limits>
#include <random>

namespace vw::client {
namespace {

TEST(PersonFileTest, ReadsWhatThePackingToolWrites) {
    const auto file = PersonFile::read(PersonBytes{}.bytes());
    ASSERT_TRUE(file);
    EXPECT_EQ(file->levels().size(), 1U);
    EXPECT_EQ(file->indices().size(), 3U);
    EXPECT_EQ(file->surfaces()[0].color, "0123456789abcdef");
    EXPECT_EQ(file->surfaces()[0].slope, "");
    EXPECT_EQ(file->surfaces()[0].piece, 1U);
    EXPECT_FLOAT_EQ(file->pieces()[0].dyes[1].z, 1.5F);
    EXPECT_FLOAT_EQ(file->shape().eye_height(), BodyShape{}.eye_height());
}

TEST(PersonFileTest, RefusesFilesThatWereCutShortOrAreTooLong) {
    auto bytes = PersonBytes{}.bytes();
    for (std::size_t length = 0; length < bytes.size(); ++length) {
        EXPECT_FALSE(PersonFile::read(std::span{bytes}.first(length))) << length;
    }
    bytes.push_back(std::byte{0});
    EXPECT_FALSE(PersonFile::read(bytes));
}

TEST(PersonFileTest, TellsTheVersionOfFilesItCannotRead) {
    PersonBytes person;
    person.version = PersonFile::kVersion + 1;
    EXPECT_EQ(PersonFile::version_of(person.bytes()), PersonFile::kVersion + 1);
    EXPECT_EQ(PersonFile::version_of(std::array<std::byte, 40>{}), std::nullopt);
    EXPECT_EQ(PersonFile::version_of({}), std::nullopt);
}

TEST(PersonFileTest, ReadsOnlyFormatsThatItKnows) {
    PersonBytes person;
    for (std::uint32_t version = 0; version <= PersonFile::kVersion + 1; ++version) {
        person.version = version;
        const bool is_known = version >= PersonFile::kOldestVersion && version <= PersonFile::kVersion;
        EXPECT_EQ(PersonFile::read(person.bytes()).has_value(), is_known) << version;
    }
}

TEST(PersonFileTest, SortsTrianglesButNotHairAndWhatBlends) {
    PersonBytes person;
    person.points.resize(8, person.points.front());
    person.level.points.count = 8;
    // Two strips that take turns, and the same once more for hair.
    const std::vector<std::uint16_t> strips{0, 1, 2, 4, 5, 6, 2, 1, 3, 6, 5, 7};
    person.indices = strips;
    person.indices.insert(person.indices.end(), strips.begin(), strips.end());
    person.level.solid = {0, 12};
    person.level.cut = {12, 6};
    person.level.soft = {18, 6};
    auto file = PersonFile::read(person.bytes());
    ASSERT_TRUE(file);
    const auto before = file->indices();
    EXPECT_FLOAT_EQ(file->points_per_triangle(), 2.0F);
    file->improve_order();
    const std::span after{file->indices()};
    EXPECT_TRUE(std::ranges::is_permutation(after.first(12), std::span{before}.first(12)));
    EXPECT_TRUE(std::ranges::equal(after.last(12), std::span{before}.last(12)));
}

struct Damage {
    const char* name;
    std::function<void(PersonBytes&)> apply;
};

class PersonFileDamageTest : public testing::TestWithParam<Damage> {};

TEST_P(PersonFileDamageTest, IsRefused) {
    PersonBytes person;
    GetParam().apply(person);
    EXPECT_FALSE(PersonFile::read(person.bytes()));
}

constexpr auto kNotANumber = std::numeric_limits<float>::quiet_NaN();

INSTANTIATE_TEST_SUITE_P(
    Damages, PersonFileDamageTest,
    testing::Values(Damage{"OtherVersion", [](auto& p) { p.version = 1; }},
                    Damage{"OtherSkeleton", [](auto& p) { p.bones = 64; }},
                    Damage{"NameWithAPath", [](auto& p) { p.color = "../../etc/passwd"; }},
                    Damage{"UnknownSurface", [](auto& p) { p.kind = 4; }},
                    Damage{"RoughnessIsNotANumber", [](auto& p) { p.roughness = kNotANumber; }},
                    Damage{"UnknownPiece", [](auto& p) { p.piece = 2; }},
                    Damage{"PieceWithoutDye", [](auto& p) { p.pieces[0].dye_count = 0; }},
                    Damage{"TooManyDyes", [](auto& p) { p.pieces[0].dye_count = 9; }},
                    Damage{"TooManyPieces", [](auto& p) { p.pieces.resize(9, p.pieces[0]); }},
                    Damage{"DyeIsNotANumber", [](auto& p) { p.pieces[0].dyes[7].y = kNotANumber; }},
                    Damage{"DyeThatGlows", [](auto& p) { p.pieces[0].dyes[0].x = 100.0F; }},
                    Damage{"SizeIsNotANumber", [](auto& p) { p.size.y = kNotANumber; }},
                    Damage{"HugeBody", [](auto& p) { p.size.y = 1.0e9F; }},
                    Damage{"BoneIsNotANumber", [](auto& p) { p.places[40].x = kNotANumber; }},
                    Damage{"NoLegs", [](auto& p) { p.places.fill({}); }},
                    Damage{"PointOfNoSurface", [](auto& p) { p.points[1].surface = 1; }},
                    Damage{"PointOfNoBone", [](auto& p) { p.points[2].bones[3] = 69; }},
                    Damage{"PointWithoutWeight", [](auto& p) { p.points[0].weights = {1, 0, 0, 0}; }},
                    Damage{"UnknownShape", [](auto& p) { p.moves[0].shape = 65; }},
                    Damage{"MovesOutside", [](auto& p) { p.starts[1] = 2; }},
                    Damage{"MovesBackwards", [](auto& p) { p.starts = {1, 0}; }},
                    Damage{"TooFewStarts", [](auto& p) { p.level.moved_count = 2; }},
                    Damage{"IndexOutside", [](auto& p) { p.indices[2] = 3; }},
                    Damage{"HalfATriangle", [](auto& p) { p.level.solid.count = 2; }},
                    Damage{"RangeOutside", [](auto& p) { p.level.cut = {1, 3}; }},
                    Damage{"RangeThatWrapsAround", [](auto& p) { p.level.soft = {0xFFFF'FFFF, 3}; }},
                    Damage{"PointsOutside", [](auto& p) { p.level.points = {1, 3}; }},
                    Damage{"AllPointsMove",
                           [](auto& p) { p.level.moved_count = 0xFFFF'FFFF; }}),
    [](const auto& damage) { return std::string{damage.param.name}; });

TEST(PersonFileTest, NeverReadsOutsideADamagedFile) {
    const auto whole = PersonBytes{}.bytes();
    std::mt19937 random{1};
    for (int attempt = 0; attempt < 20'000; ++attempt) {
        auto bytes = whole;
        for (int change = 0; change < 3; ++change) {
            bytes[random() % bytes.size()] = static_cast<std::byte>(random());
        }
        if (const auto file = PersonFile::read(bytes)) {
            for (const auto index : file->indices()) {
                EXPECT_LT(index, file->points().size());
            }
        }
    }
}

}  // namespace
}  // namespace vw::client
