#include "../Body/PersonBytes.hpp"

#include <VWClientCore/Look/PersonColors.hpp>
#include <VWClientCore/Look/PersonNote.hpp>
#include <VWClientCore/Look/Tone.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using avatar::AvatarLook;
using avatar::LookSlot;
using avatar::Vector3;

/// One triangle of a single surface, whose points reach from `low` to `high`, in metres.
PersonFile person(std::uint32_t kind, std::uint32_t piece, float low = 0.0F, float high = 1.0F) {
    PersonBytes bytes;
    bytes.kind = kind;
    bytes.piece = piece;
    for (auto& point : bytes.points) {
        point.tint = {255, 255, 255};
    }
    const auto place = [](float metres) { return static_cast<std::uint16_t>(metres / 2.0F * 65535.0F); };
    bytes.points[0].place[1] = bytes.points[1].place[1] = place(low);
    bytes.points[2].place[1] = place(high);
    return PersonFile::read(bytes.bytes()).value();
}

AvatarLook tinted(LookSlot slot, std::uint32_t tint) {
    AvatarLook look;
    look.wear(slot, {.id = {}, .tint = tint});
    return look;
}

std::vector<PersonColors::Seen> all_like(const Vector3& light) { return std::vector(3, PersonColors::Seen{light, 1.0F}); }

constexpr Vector3 kTan{0.5F, 0.3F, 0.2F};

TEST(PersonColorsTest, SkinGetsTheToneThatWasChosen) {
    const PersonColors colors{person(1, 0), all_like(kTan)};
    const auto dye = colors.dyes_for(tinted(LookSlot::Skin, 0xC0'88'62))[PersonColors::kSkin];
    EXPECT_TRUE(dye.replaces);
    EXPECT_EQ(Tone::to_color(dye.color), 0xC0'88'62U);
}

TEST(PersonColorsTest, WithoutAChoiceNothingChanges) {
    const PersonColors colors{person(1, 0), all_like(kTan)};
    for (const auto& dye : colors.dyes_for({})) {
        EXPECT_EQ(dye, (PersonColors::Dye{{1, 1, 1}, false}));
    }
}

TEST(PersonColorsTest, AHairColorAlsoChangesTheHairThatIsPartOfTheSkin) {
    const PersonColors colors{person(1, 0), all_like(kTan)};
    const auto dyes = colors.dyes_for(tinted(LookSlot::Hair, 0xC2'A0'6A));
    EXPECT_EQ(dyes[PersonColors::kSkin], (PersonColors::Dye{*colors.average(PersonColors::kSkin), true}));
    EXPECT_EQ(Tone::to_color(dyes[PersonColors::kHair].color), 0xC2'A0'6AU);
    EXPECT_LT(dyes[PersonColors::kBrows].color.x, dyes[PersonColors::kHair].color.x);
    // Blond gets brown brows, and not green ones.
    EXPECT_GT(dyes[PersonColors::kBrows].color.x / dyes[PersonColors::kBrows].color.y,
              dyes[PersonColors::kHair].color.x / dyes[PersonColors::kHair].color.y);
    EXPECT_EQ(colors.growth_for(tinted(LookSlot::Hair, 0xC2'A0'6A)), dyes[PersonColors::kBrows].color);
}

TEST(PersonColorsTest, ABeardDoesNotCountAsSkin) {
    auto seen = all_like(kTan);
    seen[1].light = {0.01F, 0.01F, 0.01F};
    const PersonColors colors{person(1, 0), seen};
    const auto skin = colors.average(PersonColors::kSkin);
    ASSERT_TRUE(skin);
    EXPECT_FLOAT_EQ(skin->x, kTan.x);
    EXPECT_FLOAT_EQ(skin->z, kTan.z);
}

/// Eyes whose first point is on an iris, and whose others are on the white.
PersonColors eyes(const Vector3& iris) {
    PersonBytes bytes;
    bytes.kind = 3;
    bytes.piece = 0;
    bytes.points[0].uv = {static_cast<std::uint16_t>(0.27F * 65535.0F), static_cast<std::uint16_t>(0.63F * 65535.0F)};
    bytes.points[0].place[1] = bytes.points[1].place[1] = 65535;
    auto seen = all_like({0.8F, 0.8F, 0.8F});
    seen[0].light = iris;
    return {PersonFile::read(bytes.bytes()).value(), seen};
}

TEST(PersonColorsTest, OnlyTheIrisIsTheColorOfEyes) {
    const auto colors = eyes({0.1F, 0.2F, 0.4F});
    EXPECT_FLOAT_EQ(colors.average(PersonColors::kEyes).value_or(Vector3{}).z, 0.4F);
    EXPECT_FALSE(colors.dyes_for({})[PersonColors::kEyes].replaces);
    const auto dye = colors.dyes_for(tinted(LookSlot::Eyes, 0x44'74'98))[PersonColors::kEyes];
    EXPECT_EQ(Tone::to_color(dye.color), 0x44'74'98U);
}

TEST(PersonColorsTest, LightEyesGetDarkerInVeryDarkSkinUnlessTheyWereChosen) {
    const auto light = eyes({0.4F, 0.5F, 0.5F});
    EXPECT_TRUE(light.dyes_for(tinted(LookSlot::Skin, 0x38'23'1A))[PersonColors::kEyes].replaces);
    EXPECT_FALSE(light.dyes_for(tinted(LookSlot::Skin, 0xC5'91'76))[PersonColors::kEyes].replaces);
    auto look = tinted(LookSlot::Skin, 0x38'23'1A);
    look.wear(LookSlot::Eyes, {.id = {}, .tint = 0x86'A6'B8});
    EXPECT_EQ(Tone::to_color(light.dyes_for(look)[PersonColors::kEyes].color), 0x86'A6'B8U);
    const auto brown = eyes({0.05F, 0.02F, 0.01F});
    EXPECT_FALSE(brown.dyes_for(tinted(LookSlot::Skin, 0x38'23'1A))[PersonColors::kEyes].replaces);
}

TEST(PersonColorsTest, WhatIsCutOutOfAPictureDoesNotCount) {
    auto seen = all_like({0.1F, 0.1F, 0.1F});
    seen[2] = {{1.0F, 1.0F, 1.0F}, 0.0F};
    const PersonColors colors{person(2, 0), seen};
    EXPECT_FLOAT_EQ(colors.average(PersonColors::kHair).value_or(Vector3{}).x, 0.1F);
}

TEST(PersonColorsTest, ClothesComeInTheirFirstColorOrTheChosenOne) {
    PersonBytes bytes;
    bytes.pieces[0].dyes[0] = {0.3F, 0.2F, 0.1F};
    const PersonColors colors{PersonFile::read(bytes.bytes()).value(), all_like(kTan)};
    EXPECT_EQ(colors.dyes_for({})[1], (PersonColors::Dye{{0.3F, 0.2F, 0.1F}, false}));
    EXPECT_FALSE(colors.average(PersonColors::kSkin));
}

TEST(PersonColorsTest, BlackClothesKeepTheHueOfTheirNewColor) {
    const Vector3 dark{0.0065F, 0.0086F, 0.0116F};
    const PersonColors colors{person(0, 1, 0.0F, 0.1F), all_like(dark)};
    const auto dye = colors.dyes_for(tinted(LookSlot::Shoes, 0xE6'C8'8A))[1].color;
    const auto wanted = Tone::to_light(0xE6'C8'8A);
    EXPECT_LT(dye.x * dark.x, wanted.x);
    EXPECT_NEAR(dye.y * dark.y / (dye.x * dark.x), wanted.y / wanted.x, 1e-3F);
    EXPECT_NEAR(dye.z * dark.z / (dye.x * dark.x), wanted.z / wanted.x, 1e-3F);
}

TEST(PersonColorsTest, TellsWhereAPieceIsWorn) {
    const auto slot = [](float low, float high) {
        return PersonColors{person(0, 1, low, high), all_like(kTan)}.slots().front();
    };
    EXPECT_EQ(slot(0.0F, 0.12F), LookSlot::Shoes);
    EXPECT_EQ(slot(0.05F, 1.05F), LookSlot::Bottom);
    EXPECT_EQ(slot(0.85F, 1.5F), LookSlot::Top);
    EXPECT_EQ(slot(0.4F, 1.45F), LookSlot::Outfit);
    EXPECT_EQ(slot(1.6F, 1.85F), LookSlot::Hat);
}

TEST(PersonColorsTest, TheNoteNamesTheColorsAsTheyAreSeen) {
    const auto note = PersonNote::of("ada", PersonColors{person(0, 1), all_like({1, 1, 1})});
    EXPECT_EQ(note.name, "ada");
    EXPECT_FALSE(note.hair);
    ASSERT_EQ(note.pieces.size(), 1U);
    EXPECT_EQ(note.pieces[0].colors, (std::vector<std::uint32_t>{0xFF'FF'FF, Tone::to_color({0.2F, 0.4F, 1.5F})}));
}

}  // namespace
}  // namespace vw::client
