#include <VWClientCore/Things/ThingOptions.hpp>

#include "../World/Cities.hpp"

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace vw::client {
namespace {

class ThingOptionsTest : public testing::Test {
protected:
    void SetUp() override { ThingOptions::add(options, desk); }

    [[nodiscard]] std::vector<std::string> names(Ability ability, bool is_own,
                                                 const land::ActionSet& actions) const {
        Target target{.abilities = {ability}, .thing = ThingId{1}, .is_own_thing = is_own};
        target.land = LandNews{.facts = {.actions = actions}};
        std::vector<std::string> found;
        for (const auto& option : options.for_target(target)) {
            found.push_back(option.name);
        }
        return found;
    }

    using Names = std::vector<std::string>;
    ThingsLink link;
    ThingDesk desk{link, [](const std::string&) {}};
    OptionList options;
};

TEST_F(ThingOptionsTest, TheLandSaysWhatCanBeDone) {
    EXPECT_EQ(names(Ability::Ground, false, {land::Action::Build}), Names{"Build here"});
    EXPECT_EQ(names(Ability::Ground, false, {land::Action::Enter}), Names{});
    EXPECT_EQ(names(Ability::Thing, true, land::ActionSet::all()),
              (Names{"Move", "Turn", "Size", "Material", "Colour", "Take it away"}))
        << "all on one page";
    EXPECT_EQ(names(Ability::Thing, true, {}), Names{"Take it away"});
    EXPECT_EQ(names(Ability::Thing, false, {land::Action::MoveObjects}), (Names{"Move", "Turn"}));
    EXPECT_EQ(names(Ability::Thing, false, {land::Action::Manage}), Names{"Send it to its owner"});
    EXPECT_EQ(names(Ability::Thing, false, {land::Action::Build}), Names{});
}

TEST_F(ThingOptionsTest, WhatWasImportedLooksAsItWasMade) {
    Target target{.abilities = {Ability::Thing}, .thing = ThingId{1}, .is_own_thing = true, .has_material = false};
    target.land = LandNews{.facts = {.actions = land::ActionSet::all()}};
    for (const auto& option : options.for_target(target)) {
        EXPECT_NE(option.id, "thing-material");
        EXPECT_NE(option.id, "thing-color");
    }
}

TEST_F(ThingOptionsTest, EveryShapeCanBeBuilt) {
    const Target target{.abilities = {Ability::Ground},
                        .place = kCities.place(0, 0, {100, 3, 100}),
                        .land = LandNews{.facts = {.city = kCities.at(0, 0),
                                                    .actions = land::ActionSet::all()}}};
    const auto steps = options.for_target(target).front().steps(target);
    ASSERT_EQ(steps.size(), things::kShapes.size());
    for (const auto& step : steps) {
        step.act(target);
    }
    PinchClaims claims;
    desk.update(claims, {}, 0.1F);
    EXPECT_EQ(desk.moment().own.size(), things::kShapes.size());
}

}  // namespace
}  // namespace vw::client
