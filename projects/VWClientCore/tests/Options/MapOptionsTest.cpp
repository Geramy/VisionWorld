#include <VWClientCore/Options/MapOptions.hpp>

#include "../World/Cities.hpp"

#include <gtest/gtest.h>

namespace vw::client {
namespace {

TEST(MapOptionsTest, OpensTheLargeMapFromTheSmallOneOnly) {
    OptionList options;
    int opened = 0;
    MapOptions::add(options, {.open_large_map = [&] { ++opened; }, .set_mark = [](const auto&) {}});
    Target target{.abilities = {Ability::Map}};
    EXPECT_EQ(options.for_target(target).front().id, "big-map");
    EXPECT_TRUE(options.act("big-map", target));
    EXPECT_EQ(opened, 1);
    target.is_on_large_map = true;
    EXPECT_FALSE(options.act("big-map", target));
}

TEST(MapOptionsTest, MarksAPlaceAndTakesTheMarkAway) {
    OptionList options;
    std::optional<wire::WorldPosition> mark;
    MapOptions::add(options, {.open_large_map = [] {}, .set_mark = [&](const auto& place) { mark = place; }});
    Target target{.abilities = {Ability::Map}, .place = kCities.place(3, 4, {})};
    EXPECT_FALSE(options.act("unmark", target));
    EXPECT_TRUE(options.act("mark", target));
    ASSERT_TRUE(mark);
    EXPECT_EQ(*mark, target.place);
    target.is_marked = true;
    EXPECT_FALSE(options.act("mark", target));
    EXPECT_TRUE(options.act("unmark", target));
    EXPECT_FALSE(mark);
}

}  // namespace
}  // namespace vw::client
