#include "../Story/StoryWorld.hpp"

#include <VWBot/Ownership/LandStory.hpp>
#include <VWBot/Things/ThingStory.hpp>

namespace vw::bot {
namespace {

class ThingStoryTest : public StoryWorld {
protected:
    static constexpr land::CityPlace kCity{.x = 0, .z = 1};

    [[nodiscard]] ThingStory<Transport> story() {
        return {ann(), bob(), kCity, [this] { return pass(); }};
    }
};

TEST_F(ThingStoryTest, WhatPeopleBuildIsSeenAndStillThereAfterARestart) {
    LandStory<Transport> land{ann(), bob(), {.city = kCity}, [this] { return pass(); }};
    ASSERT_EQ(land.build(), std::vector<std::string>{});
    EXPECT_EQ(story().build(), std::vector<std::string>{});
    start();
    EXPECT_EQ(story().verify(), std::vector<std::string>{});
}

}  // namespace
}  // namespace vw::bot
