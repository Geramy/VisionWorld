#include <VWClientCore/Things/ThingRest.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <optional>
#include <vector>

namespace vw::client {
namespace {

using things::Thing;

Thing box_at(std::uint64_t id, float x, float y, float z) {
    return {.id = ThingId{id}, .pose = {.place = things::ThingPlace::at({x, y, z})}};
}

class ThingRestTest : public testing::Test {
protected:
    /// Of a box with sides of a metre.
    std::optional<float> below(float x, float y, float z) {
        return rest.below({{}, box_at(1, x, y, z)});
    }

    ThingsMoment things{.own = {{{}, box_at(2, 50, 1.5F, 50)}}};
    ThingRest::Ground ground = [](const wire::WorldPosition&) { return std::optional{1.0F}; };
    ThingRest rest{things, ground};
};

TEST_F(ThingRestTest, LiesOnTheGroundOrOnAnotherThing) {
    EXPECT_EQ(below(60, 5, 50), 1.0F);
    EXPECT_EQ(below(50.4F, 5, 50), 2.0F);
    EXPECT_EQ(below(51.0F, 5, 50), 1.0F) << "it only touches the other";
    EXPECT_EQ(below(50.4F, 1.5F, 50), 1.0F) << "the other is beside it, not below";
}

TEST_F(ThingRestTest, KnowsWhatLies) {
    EXPECT_TRUE(rest.holds({{}, box_at(1, 60, 1.6F, 50)}));
    EXPECT_FALSE(rest.holds({{}, box_at(1, 60, 3, 50)})) << "it hangs in the air";
    EXPECT_FALSE(rest.holds({{}, box_at(1, 60, 1, 50)})) << "half of it is in the ground";
    EXPECT_TRUE(rest.holds({{}, box_at(2, 50, 1.5F, 50)})) << "it does not lie on itself";
}

TEST_F(ThingRestTest, SettlesDown) {
    EXPECT_FLOAT_EQ(rest.settled({{}, box_at(1, 50, 9, 50)}).pose.place.metres().y, 2.5F);
    ground = {};
    EXPECT_EQ(rest.settled({{}, box_at(1, 50, 9, 50)}), box_at(1, 50, 9, 50));
}

TEST_F(ThingRestTest, OnASlopeNoCornerHangsInTheAir) {
    ground = [](const wire::WorldPosition& place) {
        return std::optional{(place.local().x() - 60.0F) * 0.5F};
    };
    EXPECT_FLOAT_EQ(below(60, 5, 70).value_or(9), -0.25F);
    ground = [](const wire::WorldPosition& place) {
        return std::optional{(place.local().x() - 60.0F) * 4.0F};
    };
    EXPECT_FLOAT_EQ(below(60, 5, 70).value_or(9), -0.5F) << "half of it at most is in the ground";
}

}  // namespace
}  // namespace vw::client
