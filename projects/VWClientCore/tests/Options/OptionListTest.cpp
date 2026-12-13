#include <VWClientCore/Options/OptionList.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

// Nothing in the world has these yet.
constexpr auto kSeat = static_cast<Ability>(100);
constexpr auto kLamp = static_cast<Ability>(101);
constexpr auto kObject = static_cast<Ability>(102);

bool always(const Target&) {
    return true;
}

Option option(const char* id, OptionPlace place) {
    return {.id = id, .name = id, .place = place, .applies = always, .act = [](const Target&) {}};
}

OptionList furniture(const bool& is_owner) {
    OptionList list;
    auto remove = option("delete", OptionPlace::Owner);
    remove.applies = [&is_owner](const Target&) { return is_owner; };
    list.add(kObject, remove);
    list.add(kObject, option("details", OptionPlace::Middle));
    list.add(kSeat, option("sit", OptionPlace::First));
    list.add(kLamp, option("brightness", OptionPlace::Middle));
    list.add(kLamp, option("switch", OptionPlace::First));
    list.add(kLamp, option("details", OptionPlace::Middle));
    return list;
}

std::vector<std::string> names(const std::vector<Option>& options) {
    std::vector<std::string> names;
    for (const auto& option : options) {
        names.push_back(option.name);
    }
    return names;
}

using Names = std::vector<std::string>;

TEST(OptionListTest, OffersNothingForNothing) {
    const bool is_owner = true;
    EXPECT_TRUE(furniture(is_owner).for_target({}).empty());
}

TEST(OptionListTest, OffersWhatTheAbilityBrings) {
    const bool is_owner = false;
    const auto list = furniture(is_owner);
    EXPECT_EQ(names(list.for_target({.abilities = {kSeat}})), Names{"sit"});
    EXPECT_EQ(names(list.for_target({.abilities = {kLamp}})), (Names{"switch", "brightness", "details"}));
}

TEST(OptionListTest, CombinesAbilitiesWithTheMainThingFirstAndTheOwnersLast) {
    const bool is_owner = true;
    const auto both = furniture(is_owner).for_target({.abilities = {kObject, kLamp, kSeat}});
    EXPECT_EQ(names(both), (Names{"sit", "switch", "details", "brightness", "delete"}));
}

TEST(OptionListTest, LeavesOutWhatDoesNotApply) {
    const bool is_owner = false;
    const auto list = furniture(is_owner);
    EXPECT_EQ(names(list.for_target({.abilities = {kObject}})), Names{"details"});
}

TEST(OptionListTest, ActsOnTheTarget) {
    OptionList list;
    float went = 0.0F;
    auto jump = option("jump", OptionPlace::First);
    jump.applies = [](const Target& target) { return target.metres_away < 100.0F; };
    jump.act = [&](const Target& target) { went = target.metres_away; };
    list.add(Ability::Ground, jump);

    EXPECT_TRUE(list.act("jump", {.abilities = {Ability::Ground}, .metres_away = 30.0F}));
    EXPECT_FLOAT_EQ(went, 30.0F);
    EXPECT_FALSE(list.act("jump", {.abilities = {Ability::Ground}, .metres_away = 300.0F}));
    EXPECT_FALSE(list.act("jump", {.abilities = {Ability::Person}, .metres_away = 3.0F}));
    EXPECT_FALSE(list.act("sit", {.abilities = {Ability::Ground}, .metres_away = 3.0F}));
    EXPECT_FLOAT_EQ(went, 30.0F);
}

TEST(OptionListTest, KnowsWhenAnOptionIsNoLongerPossible) {
    bool is_friend = false;
    const Option ask{.id = "ask", .applies = [&](const Target&) { return !is_friend; }};
    EXPECT_TRUE(ask.is_possible({}));
    is_friend = true;
    EXPECT_FALSE(ask.is_possible({}));
    EXPECT_TRUE((Option{.id = "wave"}).is_possible({})) << "it has no condition";
}

}  // namespace
}  // namespace vw::client
