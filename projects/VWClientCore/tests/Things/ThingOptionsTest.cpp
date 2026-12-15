#include <VWClientCore/Things/ThingOptions.hpp>

#include "../World/Cities.hpp"
#include "BuildersClient.hpp"

#include <gtest/gtest.h>

#include <algorithm>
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
              (Names{"Move", "Turn", "Size", "Material", "Colour", "Take it away"}));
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

TEST_F(ThingOptionsTest, PhysicsAndCollisionLiveInsideEditModeDeskCommands) {
    const auto city = kCities.at(0, 0);
    BuildersClient client;
    client.show({{.id = ThingId{9},
                  .form = {.shape = things::Shape::Box},
                  .pose = {.place = things::ThingPlace::at({100, 1, 100})},
                  .hold = things::Hold::Fixed,
                  .owner = PersonId{1}}});
    link.run(client);
    PinchClaims claims;
    desk.update(claims, {}, 0.1F);

    const Target target{.abilities = {Ability::Thing},
                        .thing = ThingId{9},
                        .is_own_thing = true,
                        .land = LandNews{.facts = {.city = city, .actions = land::ActionSet::all()}}};
    const auto found = options.for_target(target);
    // Physics and Script live inside Edit Mode tabs, not as separate top-level menu rows.
    EXPECT_EQ(std::ranges::find(found, "thing-physics", &Option::id), found.end());
    EXPECT_EQ(std::ranges::find(found, "thing-script", &Option::id), found.end());

    desk.set_interactable(ThingId{9}, true);
    desk.update(claims, {}, 0.1F);
    ASSERT_EQ(desk.moment().own.size(), 1U);
    EXPECT_TRUE(desk.moment().own[0].thing.interactable);

    desk.set_interactable(ThingId{9}, false);
    desk.update(claims, {}, 0.1F);
    ASSERT_EQ(desk.moment().own.size(), 1U);
    EXPECT_FALSE(desk.moment().own[0].thing.interactable);

    desk.set_hold(ThingId{9}, things::Hold::Loose);
    desk.update(claims, {}, 0.1F);
    ASSERT_EQ(desk.moment().own.size(), 1U);
    EXPECT_EQ(desk.moment().own[0].thing.hold, things::Hold::Loose);

    desk.set_hold(ThingId{9}, things::Hold::Phantom);
    desk.update(claims, {}, 0.1F);
    ASSERT_EQ(desk.moment().own.size(), 1U);
    EXPECT_EQ(desk.moment().own[0].thing.hold, things::Hold::Phantom);

    desk.set_collision(ThingId{9}, things::CollisionShape::Box);
    desk.update(claims, {}, 0.1F);
    ASSERT_EQ(desk.moment().own.size(), 1U);
    EXPECT_EQ(desk.moment().own[0].thing.collision, things::CollisionShape::Box);

    desk.set_hold(ThingId{9}, things::Hold::Fixed);
    desk.update(claims, {}, 0.1F);
    ASSERT_EQ(desk.moment().own.size(), 1U);
    EXPECT_EQ(desk.moment().own[0].thing.hold, things::Hold::Fixed);
}

TEST(ThingEditOptionTest, EditOptionAppearsFirstForAnyObjectAndOpensInspector) {
    ThingsLink link;
    ThingDesk desk{link, [](std::string) {}};
    OptionList options;
    ThingId opened{};
    ThingOptions::add(options, desk, {}, [&](ThingId id) { opened = id; });

    const Target target{.abilities = {Ability::Thing},
                        .thing = ThingId{281474976713467ULL},
                        .is_own_thing = false};
    const auto found = options.for_target(target);
    const auto edit_it = std::ranges::find(found, "thing-edit", &Option::id);
    ASSERT_NE(edit_it, found.end());
    EXPECT_EQ(edit_it->name, "Edit");
    edit_it->act(target);
    EXPECT_EQ(opened, ThingId{281474976713467ULL});
}

}  // namespace
}  // namespace vw::client
