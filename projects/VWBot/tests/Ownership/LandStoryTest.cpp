#include "../Story/StoryCity.hpp"
#include "../Story/StoryWorld.hpp"

#include <VWBot/Ownership/LandStory.hpp>

namespace vw::bot {
namespace {

class LandStoryTest : public StoryWorld {
protected:
    [[nodiscard]] LandStory<Transport> story() {
        return {ann(), bob(), {.city = StoryCity::of(ann())}, [this] { return pass(); }};
    }
};

TEST_F(LandStoryTest, ABuiltCityIsThereAndStillThereAfterARestart) {
    EXPECT_EQ(story().build(), std::vector<std::string>{});
    EXPECT_EQ(story().verify(), std::vector<std::string>{});
    start();
    EXPECT_EQ(story().verify(), std::vector<std::string>{});
}

}  // namespace
}  // namespace vw::bot
