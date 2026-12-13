#include <VWClientCore/Options/LandOptions.hpp>

#include "../World/Cities.hpp"
#include "../Ownership/DividedCity.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace vw::client {
namespace {

class LandOptionsTest : public ::testing::Test {
protected:
    LandOptionsTest() {
        LandOptions::add(options, {.ask_for_name = [this](const auto& wish) { nameless = wish; },
                                   .request = [this](const auto& wish) { requested = wish; },
                                   .heirs = [] { return std::vector<Heir>{}; },
                                   .rights = std::make_shared<RightsLink>(),
                                   .open_rights = [] {}});
    }

    [[nodiscard]] std::vector<std::string> rows_for(const Target& target) const {
        std::vector<std::string> ids;
        for (const auto& option : options.for_target(target)) {
            ids.push_back(option.id);
        }
        return ids;
    }

    static Target own_land(land::LandState state) {
        Target target{.abilities = {Ability::Ground}};
        target.land = LandNews{.facts = {.area = AreaId{9}, .state = state}};
        target.land->facts.options.add(land::LandOption::SetRoad);
        return target;
    }

    OptionList options;
    std::optional<land::LandRequest> nameless;
    std::optional<land::LandRequest> requested;
};

TEST_F(LandOptionsTest, ShowsNothingThatTheServerDoesNotAllow) {
    Target target{.abilities = {Ability::Ground}};
    EXPECT_TRUE(rows_for(target).empty()) << "the server has not answered";
    target.land = LandNews{.facts = {.claim_refusal = land::Refusal::HasFreeCity}};
    EXPECT_TRUE(rows_for(target).empty());
}

TEST_F(LandOptionsTest, ClaimsTheCityThatWasPointedAt) {
    Target target{.abilities = {Ability::Map}};
    target.land = LandNews{.facts = {.city = kCities.at(4, -2)}};
    target.land->facts.options.add(land::LandOption::Claim);
    EXPECT_EQ(rows_for(target), std::vector<std::string>{"claim"});
    EXPECT_TRUE(options.act("claim", target));
    EXPECT_EQ(nameless, land::LandRequest(land::ClaimCity{.place = kCities.at(4, -2), .name = {}}));
}

TEST_F(LandOptionsTest, CutsOffAPieceInTwoSteps) {
    auto target = own_land(land::LandState::Owned);
    target.land->facts.area = DividedCity::kCity;
    target.land->facts.options.add(land::LandOption::Split);
    target.land->city = std::make_shared<const land::CityPlan>(DividedCity::with({}));
    const auto options_there = options.for_target(target);
    const auto split = std::ranges::find(options_there, "split", &Option::id);
    ASSERT_NE(split, options_there.end());
    const auto steps = split->steps(target);
    ASSERT_EQ(steps.size(), 4U);
    EXPECT_EQ(steps[1].name, "64 x 64 m");
    EXPECT_EQ(steps[1].square_metres_wide, 64);
    EXPECT_EQ(steps[1].piece, land::TileSet::rectangle({.x = 0, .z = 0}, 4, 4));
    steps[1].act(target);
    ASSERT_TRUE(requested);
    const auto* wish = std::get_if<land::SplitArea>(&*requested);
    ASSERT_NE(wish, nullptr);
    EXPECT_EQ(wish->area, DividedCity::kCity);
    EXPECT_EQ(wish->piece, land::TileSet::rectangle({.x = 0, .z = 0}, 4, 4));
}

TEST_F(LandOptionsTest, JoinsWithAPieceBesideIt) {
    auto target = own_land(land::LandState::Owned);
    target.land->facts.options.add(land::LandOption::Merge);
    target.land->city = std::make_shared<const land::CityPlan>(DividedCity::with(
        {{AreaId{9}, land::TileSet::rectangle({.x = 60, .z = 0}, 4, 64)}}));
    const auto options_there = options.for_target(target);
    const auto join = std::ranges::find(options_there, "join", &Option::id);
    ASSERT_NE(join, options_there.end());
    const auto steps = join->steps(target);
    ASSERT_EQ(steps.size(), 1U);
    EXPECT_EQ(steps.front().name, "To the west");
    EXPECT_EQ(steps.front().piece, land::TileSet::rectangle({.x = 0, .z = 0}, 60, 64));
    steps.front().act(target);
    EXPECT_EQ(requested, land::LandRequest(land::MergeAreas{.area = AreaId{9}, .other = DividedCity::kCity}));
}

TEST_F(LandOptionsTest, MakesARoadAndEndsIt) {
    const auto parcel = own_land(land::LandState::Owned);
    EXPECT_EQ(rows_for(parcel), std::vector<std::string>{"make-road"});
    EXPECT_TRUE(options.act("make-road", parcel));
    EXPECT_EQ(requested, land::LandRequest(land::SetRoad{.area = AreaId{9}, .is_road = true}));

    const auto road = own_land(land::LandState::Road);
    EXPECT_EQ(rows_for(road), std::vector<std::string>{"end-road"});
    EXPECT_TRUE(options.act("end-road", road));
    EXPECT_EQ(requested, land::LandRequest(land::SetRoad{.area = AreaId{9}, .is_road = false}));
}

TEST_F(LandOptionsTest, AsksForTheNewNameOfACity) {
    auto target = own_land(land::LandState::Owned);
    EXPECT_FALSE(options.act("rename", target));
    target.land->facts.options.add(land::LandOption::Rename);
    EXPECT_TRUE(options.act("rename", target));
    EXPECT_EQ(nameless, land::LandRequest(land::RenameCity{.area = AreaId{9}, .name = {}}));
}

TEST_F(LandOptionsTest, LetsLandGoOnlyWhenItIsChosenTwice) {
    auto target = own_land(land::LandState::Owned);
    target.land->facts.options.add(land::LandOption::LetGo);
    const auto options_there = options.for_target(target);
    const auto let_go = std::ranges::find(options_there, "let-go", &Option::id);
    ASSERT_NE(let_go, options_there.end());
    let_go->act(target);
    EXPECT_EQ(requested, land::LandRequest(land::LetGo{AreaId{9}})) << "the server warns them";
    EXPECT_FALSE(let_go->note.empty());

    const auto steps = let_go->steps(target);
    ASSERT_EQ(steps.size(), 2U);
    requested.reset();
    steps[0].act(target);
    EXPECT_FALSE(requested) << steps[0].name;
    steps[1].act(target);
    EXPECT_EQ(requested, land::LandRequest(land::LetGo{AreaId{9}}));
}

}  // namespace
}  // namespace vw::client
