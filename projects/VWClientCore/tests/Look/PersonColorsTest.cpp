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

constexpr std::array kPicture{Vector3{0.5F, 0.4F, 0.2F}};

TEST(PersonColorsTest, SkinGetsTheToneThatWasChosen) {
    const PersonColors colors{person(1, 0), kPicture};
    const auto dye = colors.dyes_for(tinted(LookSlot::Skin, 0xC0'88'62))[PersonColors::kSkin];
    EXPECT_EQ(Tone::to_color({dye.x * 0.5F, dye.y * 0.4F, dye.z * 0.2F}), 0xC0'88'62U);
}

TEST(PersonColorsTest, WithoutAChoiceNothingChanges) {
    const PersonColors colors{person(1, 0), kPicture};
    for (const auto& dye : colors.dyes_for({})) {
        EXPECT_EQ(dye, (Vector3{1, 1, 1}));
    }
}

TEST(PersonColorsTest, ClothesComeInTheirFirstColorOrTheChosenOne) {
    PersonBytes bytes;
    bytes.pieces[0].dyes[0] = {0.3F, 0.2F, 0.1F};
    const PersonColors colors{PersonFile::read(bytes.bytes()).value(), kPicture};
    EXPECT_EQ(colors.dyes_for({})[1], (Vector3{0.3F, 0.2F, 0.1F}));
    EXPECT_FALSE(colors.average(PersonColors::kSkin));
}

TEST(PersonColorsTest, BlackHairCanBecomeLight) {
    const std::array dark{Vector3{0.01F, 0.01F, 0.01F}};
    const PersonColors colors{person(2, 0), dark};
    const auto dye = colors.dyes_for(tinted(LookSlot::Hair, 0xC2'A0'6A))[PersonColors::kHair];
    EXPECT_EQ(Tone::to_color(dye * 0.01F), 0xC2'A0'6AU);
}

TEST(PersonColorsTest, TellsWhereAPieceIsWorn) {
    const auto slot = [](float low, float high) {
        return PersonColors{person(0, 1, low, high), kPicture}.slots().front();
    };
    EXPECT_EQ(slot(0.0F, 0.12F), LookSlot::Shoes);
    EXPECT_EQ(slot(0.05F, 1.05F), LookSlot::Bottom);
    EXPECT_EQ(slot(0.85F, 1.5F), LookSlot::Top);
    EXPECT_EQ(slot(0.4F, 1.45F), LookSlot::Outfit);
    EXPECT_EQ(slot(1.6F, 1.85F), LookSlot::Hat);
}

TEST(PersonColorsTest, TheNoteNamesTheColorsAsTheyAreSeen) {
    const auto note = PersonNote::of("ada", PersonColors{person(0, 1), std::array{Vector3{1, 1, 1}}});
    EXPECT_EQ(note.name, "ada");
    EXPECT_FALSE(note.hair);
    ASSERT_EQ(note.pieces.size(), 1U);
    EXPECT_EQ(note.pieces[0].colors, (std::vector<std::uint32_t>{0xFF'FF'FF, Tone::to_color({0.2F, 0.4F, 1.5F})}));
}

}  // namespace
}  // namespace vw::client
