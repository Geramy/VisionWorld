#include "../Story/StoryWorld.hpp"

#include <VWBot/Town/TownBuilder.hpp>

#include <string>
#include <vector>

namespace vw::bot {
namespace {

class TownStoryTest : public StoryWorld {
protected:
    [[nodiscard]] TownBuilder<Transport> builder() {
        return {ann(), [this] { return pass(); }};
    }
};

using Nothing = std::vector<std::string>;

TEST_F(TownStoryTest, ATownIsBuiltOnceAndTakenAwayWhole) {
    const auto built = builder().build();
    EXPECT_EQ(built.problems, Nothing{});
    EXPECT_EQ(built.placed, built.standing);
    EXPECT_GT(built.standing, 1'500U);

    start();
    const auto again = builder().build();
    EXPECT_EQ(again.problems, Nothing{});
    EXPECT_EQ(again.placed + again.removed, 0U);
    EXPECT_EQ(again.standing, built.standing);

    const auto gone = builder().remove(true);
    EXPECT_EQ(gone.problems, Nothing{});
    EXPECT_EQ(gone.removed, built.standing);
    EXPECT_TRUE(ann().known_land().own_land()->empty());
}

TEST_F(TownStoryTest, NobodyTakesAwayATownThatIsNotThere) {
    const auto gone = builder().remove(true);
    EXPECT_EQ(gone.problems, Nothing{});
    EXPECT_EQ(gone.removed, 0U);
}

}  // namespace
}  // namespace vw::bot
