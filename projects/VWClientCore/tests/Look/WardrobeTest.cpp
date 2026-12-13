#include <VWClientCore/Look/Wardrobe.hpp>

#include <gtest/gtest.h>

#include <set>

namespace vw::client {
namespace {

using avatar::AvatarLook;
using avatar::LookSlot;

Wardrobe wardrobe() {
    return Wardrobe{std::make_shared<const std::vector<PersonNote>>(std::vector<PersonNote>{
        {.name = "ada",
         .skin = 0x50'30'20,
         .hair = 0x10'10'10,
         .eyes = {},
         .pieces = {{LookSlot::Shoes, {0x11'11'11}}, {LookSlot::Top, {0xAA'00'00, 0x00'AA'00}}}},
        {.name = "hugo", .skin = 0x40'20'10, .hair = {}, .eyes = 0x99'AA'AA, .pieces = {{LookSlot::Outfit, {0x22'22'22, 0x33'33'33}}}}})};
}

AvatarLook person(std::string_view name) { return Wardrobe::with_person({}, name); }

TEST(WardrobeTest, OffersWhatThePersonHasFromTopToBottom) {
    const auto colors = wardrobe().colors(person("ada"));
    ASSERT_EQ(colors.size(), 4U);
    EXPECT_EQ(colors[0].slot, LookSlot::Skin);
    EXPECT_EQ(colors[1].slot, LookSlot::Hair);
    EXPECT_EQ(colors[2].slot, LookSlot::Top);
    EXPECT_EQ(colors[3].slot, LookSlot::Shoes);
    EXPECT_EQ(colors[2].offered[1], 0x00'AA'00U);
    EXPECT_EQ(colors[2].chosen, 0xAA'00'00U) << "as it came";
}

TEST(WardrobeTest, NoHairMeansNoColorForIt) {
    const auto colors = wardrobe().colors(person("hugo"));
    ASSERT_EQ(colors.size(), 3U);
    EXPECT_EQ(colors[1].slot, LookSlot::Eyes);
    EXPECT_EQ(colors[1].chosen, 0x99'AA'AAU);
    EXPECT_EQ(colors[2].slot, LookSlot::Outfit);
    EXPECT_TRUE(wardrobe().colors(person("nobody")).empty());
}

TEST(WardrobeTest, AChosenColorIsKept) {
    const auto look = Wardrobe::with_color(person("ada"), LookSlot::Skin, 0xFF'FF'FF);
    EXPECT_NE(look.item(LookSlot::Skin).tint, AvatarLook::kAsMade);
    EXPECT_EQ(wardrobe().colors(look)[0].chosen, 0xFE'FE'FEU);
}

TEST(WardrobeTest, TheEyesShownAsChosenAreThoseThatOneSees) {
    const auto look = Wardrobe::with_color(person("hugo"), LookSlot::Skin, 0x2A'1B'14);
    const auto eyes = wardrobe().colors(look)[1].chosen;
    EXPECT_EQ(eyes, PersonColors::eyes_for(0x99'AA'AA, 0x2A'1B'14));
    EXPECT_NE(eyes, 0x99'AA'AAU);
}

TEST(WardrobeTest, AnotherPersonKeepsSkinHairAndEyesButNotClothes) {
    auto look = Wardrobe::with_color(person("ada"), LookSlot::Skin, 0x77'55'44);
    look = Wardrobe::with_color(look, LookSlot::Eyes, 0x44'74'98);
    look = Wardrobe::with_color(look, LookSlot::Top, 0x00'AA'00);
    look = Wardrobe::with_person(look, "hugo");
    EXPECT_EQ(look.person(), "hugo");
    EXPECT_EQ(look.item(LookSlot::Skin).tint, 0x77'55'44U);
    EXPECT_EQ(look.item(LookSlot::Eyes).tint, 0x44'74'98U);
    EXPECT_EQ(look.item(LookSlot::Top).tint, AvatarLook::kAsMade);
}

TEST(WardrobeTest, SurprisesDiffer) {
    std::set<std::string> people;
    std::set<std::uint32_t> tops;
    for (std::uint64_t dice = 0; dice < 40; ++dice) {
        const auto look = wardrobe().surprise(dice);
        people.insert(look.person());
        tops.insert(look.item(LookSlot::Top).tint);
    }
    EXPECT_EQ(people.size(), 2U);
    EXPECT_GE(tops.size(), 3U);
}

}  // namespace
}  // namespace vw::client
