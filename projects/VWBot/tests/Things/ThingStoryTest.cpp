#include "../Story/StoryCity.hpp"
#include "../Story/StoryWorld.hpp"

#include <VWBot/Ownership/LandStory.hpp>
#include <VWBot/Things/ThingStory.hpp>

namespace vw::bot {
namespace {

class ThingStoryTest : public StoryWorld {
protected:
    [[nodiscard]] ThingStory<Transport> story() {
        return {ann(), bob(), StoryCity::of(ann()), [this] { return pass(); }};
    }
};

TEST_F(ThingStoryTest, WhatPeopleBuildIsSeenAndStillThereAfterARestart) {
    LandStory<Transport> land{ann(), bob(), {.city = StoryCity::of(ann())}, [this] { return pass(); }};
    ASSERT_EQ(land.build(), std::vector<std::string>{});
    EXPECT_EQ(story().build(), std::vector<std::string>{});
    start();
    EXPECT_EQ(story().verify(), std::vector<std::string>{});
}

}  // namespace
}  // namespace vw::bot
