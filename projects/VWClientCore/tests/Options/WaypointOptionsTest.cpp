#include "../World/Cities.hpp"

#include <VWClientCore/Options/WaypointOptions.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

class WaypointOptionsTest : public testing::Test {
protected:
    WaypointOptionsTest() {
        WaypointOptions::add(options_, {.set_goal = [this](const auto& place) { goal_ = place; },
                                        .show_on_map = [this](const auto& place) { on_map_ = place; },
                                        .hide = [this](const auto& id) { hidden_ = id; }});
    }

    OptionList options_;
    std::optional<wire::WorldPosition> goal_;
    std::optional<wire::WorldPosition> on_map_;
    std::optional<Waypoint::Id> hidden_;
    Target target_{.abilities = {Ability::Waypoint},
                   .place = kCities.place(3, 4, {}),
                   .waypoint = {WaypointKind::Friend, 12}};
};

TEST_F(WaypointOptionsTest, LeadsThereUntilToldToStop) {
    EXPECT_FALSE(options_.act("lead-no-more", target_));
    EXPECT_TRUE(options_.act("lead-there", target_));
    ASSERT_TRUE(goal_);
    EXPECT_EQ(goal_, target_.place);
    target_.is_marked = true;
    EXPECT_FALSE(options_.act("lead-there", target_));
    EXPECT_FALSE(options_.act("hide", target_)) << "a goal without a sign leads nowhere";
    EXPECT_TRUE(options_.act("lead-no-more", target_));
    EXPECT_FALSE(goal_);
}

TEST_F(WaypointOptionsTest, ShowsItOnTheMapAndHidesIt) {
    EXPECT_TRUE(options_.act("show-on-map", target_));
    ASSERT_TRUE(on_map_);
    EXPECT_EQ(on_map_, target_.place);
    EXPECT_TRUE(options_.act("hide", target_));
    EXPECT_EQ(hidden_, target_.waypoint);
}

}  // namespace
}  // namespace vw::client
