#include <VWClientCore/Look/ClothesSet.hpp>
#include <VWClientCore/Look/Wardrobe.hpp>

#include <gtest/gtest.h>

#include <set>

namespace vw::client {
namespace {

using avatar::AvatarLook;
using avatar::LookItemId;
using avatar::LookSlot;

constexpr LookItemId kBeach{200};

/// Only Ada has beach clothes.
Wardrobe wardrobe() {
    return Wardrobe{std::make_shared<const std::vector<PersonNote>>(std::vector<PersonNote>{
        {.name = "ada", .hair = {}, .eyes = {}, .pieces = {{LookSlot::Top, {0xAA'00'00}}, {LookSlot::Hat, {0x01'01'01}}}},
        {.name = "hugo", .hair = {}, .eyes = {}, .pieces = {{LookSlot::Top, {0x22'22'22}}}},
        {.name = "ada.beach", .hair = {}, .eyes = {}, .pieces = {{LookSlot::Top, {0xEE'EE'EE}}}}})};
}

AvatarLook person(std::string_view name) { return Wardrobe::with_person({}, name); }

TEST(ClothesSetTest, NumbersAndNamesAreThereOnce) {
    std::set<LookItemId> numbers;
    for (const auto& set : kClothesSets) {
        EXPECT_GE(set.number, kBeach) << "lower ones are single pieces or have a meaning";
        EXPECT_TRUE(numbers.insert(set.number).second);
        EXPECT_TRUE(ClothesSet::is_file_name(set.file_name("ada")));
    }
}

TEST(ClothesSetTest, AreOfferedToThoseWhoHaveThem) {
    const auto clothes = wardrobe().clothes(person("ada"));
    ASSERT_EQ(clothes.size(), 2U);
    EXPECT_TRUE(clothes[0].are_worn);
    EXPECT_EQ(clothes[1].number, kBeach);
    EXPECT_FALSE(clothes[1].are_worn);
    EXPECT_TRUE(wardrobe().clothes(person("hugo")).empty());
    EXPECT_EQ(wardrobe().people().size(), 2U) << "nobody is listed twice";
}

TEST(ClothesSetTest, BringTheirOwnPiecesAndColors) {
    auto look = Wardrobe::with_color(person("ada"), LookSlot::Skin, 0x12'34'56);
    look = Wardrobe::with_color(look, LookSlot::Top, 0x00'00'FF);
    look = Wardrobe::with_clothes(look, kBeach);
    const auto colors = wardrobe().colors(look);
    ASSERT_EQ(colors.size(), 2U) << "no hat any more";
    EXPECT_EQ(colors[0].chosen, 0x12'34'56U);
    EXPECT_EQ(colors[1].chosen, 0xEE'EE'EEU);
    EXPECT_TRUE(wardrobe().clothes(look)[1].are_worn);
}

TEST(ClothesSetTest, WhoeverDoesNotHaveThemKeepsTheirOwn) {
    const auto hugo = Wardrobe::with_person(Wardrobe::with_clothes(person("ada"), kBeach), "hugo");
    EXPECT_EQ(hugo.item(LookSlot::Outfit).id, kBeach);
    EXPECT_EQ(wardrobe().colors(hugo)[1].chosen, 0x22'22'22U);
    const auto unknown = Wardrobe::with_clothes(person("ada"), LookItemId{999});
    EXPECT_EQ(wardrobe().colors(unknown).size(), 3U);
}

}  // namespace
}  // namespace vw::client
