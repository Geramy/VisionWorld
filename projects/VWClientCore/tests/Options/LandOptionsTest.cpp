#include <VWClientCore/Options/LandOptions.hpp>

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
        LandOptions::add(options, {.claim = [this](const auto& city) { claimed = city; },
                                   .request = [this](const auto& wish) { requested = wish; }});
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
    std::optional<land::CityPlace> claimed;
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
    target.land = LandNews{.facts = {.city = {4, -2}}};
    target.land->facts.options.add(land::LandOption::Claim);
    EXPECT_EQ(rows_for(target), std::vector<std::string>{"claim"});
    EXPECT_TRUE(options.act("claim", target));
    EXPECT_EQ(claimed, (land::CityPlace{4, -2}));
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

}  // namespace
}  // namespace vw::client
