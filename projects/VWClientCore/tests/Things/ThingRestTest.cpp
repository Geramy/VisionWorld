#include <VWClientCore/Things/ThingRest.hpp>

#include "../World/Cities.hpp"

#include <VWShared/Things/CityFrame.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <optional>
#include <vector>

namespace vw::client {
namespace {

using things::Thing;

/// Around its middle the city is as flat as the planet.
const land::CityPlace kCity = kCities.at(0, 0);

Thing box_at(std::uint64_t id, float x, float y, float z) {
    return {.id = ThingId{id}, .pose = {.place = things::ThingPlace::at({x, y, z})}};
}

class ThingRestTest : public testing::Test {
protected:
    /// Of a box with sides of a metre.
    std::optional<float> below(float x, float y, float z) {
        return rest.below({kCity, box_at(1, x, y, z)});
    }

    ThingsMoment things{.own = {{kCity, box_at(2, 510, 1.5F, 510)}}};
    ThingRest::Ground ground = [](const wire::WorldPosition&) { return std::optional{1.0F}; };
    ThingRest rest{things, ground};
};

TEST_F(ThingRestTest, LiesOnTheGroundOrOnAnotherThing) {
    EXPECT_NEAR(below(520, 5, 510).value_or(9), 1.0F, 0.001F);
    EXPECT_NEAR(below(510.4F, 5, 510).value_or(9), 2.0F, 0.001F);
    EXPECT_NEAR(below(511, 5, 510).value_or(9), 1.0F, 0.001F) << "it only touches the other";
    EXPECT_NEAR(below(510.4F, 1.5F, 510).value_or(9), 1.0F, 0.001F) << "the other is beside it, not below";
}

TEST_F(ThingRestTest, KnowsWhatLies) {
    EXPECT_TRUE(rest.holds({kCity, box_at(1, 520, 1.6F, 510)}));
    EXPECT_FALSE(rest.holds({kCity, box_at(1, 520, 3, 510)})) << "it hangs in the air";
    EXPECT_FALSE(rest.holds({kCity, box_at(1, 520, 1, 510)})) << "half of it is in the ground";
    EXPECT_TRUE(rest.holds({kCity, box_at(2, 510, 1.5F, 510)})) << "it does not lie on itself";
}

TEST_F(ThingRestTest, SettlesDown) {
    EXPECT_NEAR(rest.settled({kCity, box_at(1, 510, 9, 510)}).pose.place.metres().y, 2.5F, 0.001F);
    ground = {};
    EXPECT_EQ(rest.settled({kCity, box_at(1, 510, 9, 510)}), box_at(1, 510, 9, 510));
}

TEST_F(ThingRestTest, OnASlopeNoCornerHangsInTheAir) {
    ground = [](const wire::WorldPosition& place) {
        return std::optional{(things::CityFrame{kCity}.local(place).x - 520.0F) * 0.5F};
    };
    EXPECT_NEAR(below(520, 5, 530).value_or(9), -0.25F, 0.001F);
    ground = [](const wire::WorldPosition& place) {
        return std::optional{(things::CityFrame{kCity}.local(place).x - 520.0F) * 4.0F};
    };
    EXPECT_NEAR(below(520, 5, 530).value_or(9), -0.5F, 0.001F) << "half of it at most is in the ground";
}

}  // namespace
}  // namespace vw::client
