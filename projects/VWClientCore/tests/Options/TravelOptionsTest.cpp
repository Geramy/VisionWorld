#include <VWClientCore/Options/TravelOptions.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

TEST(TravelOptionsTest, TakesThePlayerToFarThingsOnly) {
    OptionList options;
    float went = 0.0F;
    TravelOptions::add(options, [&](const Target& target) { went = target.metres_away; });

    Target target{.abilities = {Ability::Ground}, .metres_away = 40.0F};
    EXPECT_FALSE(options.act("go-to", target));
    EXPECT_TRUE(options.act("jump-here", target));
    EXPECT_EQ(went, 40.0F);

    target.can_stand = false;
    EXPECT_FALSE(options.act("jump-here", target));

    target = {.abilities = {Ability::Person}, .metres_away = 20.0F};
    EXPECT_FALSE(options.act("jump-here", target));
    EXPECT_TRUE(options.act("go-to", target));
    EXPECT_EQ(went, 20.0F);

    target = {.abilities = {Ability::Waypoint}, .metres_away = 5'000.0F};
    EXPECT_TRUE(options.act("go-there", target));
    EXPECT_EQ(went, 5'000.0F);

    target.metres_away = 1.0F;
    EXPECT_TRUE(options.for_target(target).empty());
}

}  // namespace
}  // namespace vw::client
