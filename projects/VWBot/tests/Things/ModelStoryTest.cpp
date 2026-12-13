#include "../Story/StoryWorld.hpp"

#include <VWBot/Things/ModelStory.hpp>

namespace vw::bot {
namespace {

using ModelStoryTest = StoryWorld;

TEST_F(ModelStoryTest, WhatSomebodyImportedIsSeenByOthers) {
    ModelStory<Transport> story{ann(), bob(), {.x = 0, .z = 1}, [this] { return pass(); }};
    EXPECT_EQ(story.import(), std::vector<std::string>{});
}

}  // namespace
}  // namespace vw::bot
