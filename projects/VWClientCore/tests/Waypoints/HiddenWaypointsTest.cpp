#include <VWClientCore/Waypoints/HiddenWaypoints.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

TEST(HiddenWaypointsTest, AreRememberedAsText) {
    const Waypoint::Id dora{WaypointKind::Friend, 18'446'744'073'709'551'615U};
    const Waypoint::Id start{WaypointKind::Start};
    HiddenWaypoints hidden;
    EXPECT_EQ(hidden.text(), "");
    hidden.add(dora);
    hidden.add(start);
    const HiddenWaypoints again{hidden.text()};
    EXPECT_TRUE(again.contains(dora));
    EXPECT_TRUE(again.contains(start));
    EXPECT_FALSE(again.contains({WaypointKind::Friend, 4}));
    EXPECT_EQ(again.text(), hidden.text());
}

TEST(HiddenWaypointsTest, IgnoreWhatIsNotOne) {
    for (const auto* text : {"", "x", "3", "3:", "3:4", ":4 ", "-1:4 ", "99:4 "}) {
        EXPECT_EQ(HiddenWaypoints{text}.text(), "") << text;
    }
    EXPECT_EQ(HiddenWaypoints{"3:4 99:1 4:0 rest"}.text(), "3:4 4:0 ");
}

}  // namespace
}  // namespace vw::client
