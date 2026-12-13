#include "../Story/StoryWorld.hpp"

#include <VWBot/Story/Storyteller.hpp>
#include <VWBot/Town/TownBuilder.hpp>
#include <VWShared/Land/LandRequest.hpp>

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
    // The rest of the city waits for others.
    ASSERT_EQ(ann().known_land().own_land()->size(), 1U);
    EXPECT_EQ(ann().known_land().own_land()->front().tiles.size(), 16U * 14U);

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

TEST_F(TownStoryTest, SomebodyElseMayHaveTheRestOfTheCity) {
    auto town = builder();
    const auto built = town.build();
    ASSERT_EQ(built.problems, Nothing{});

    // Bob said nothing for so long that the server let go of him.
    start();
    Storyteller<Transport> story{[this] { return pass(); }};
    story.ask(bob(), land::LandRequest{land::ClaimCity{*town.city(), "Bobville"}}, "Claiming the rest");
    story.expect("the rest is Bob's", [this] { return !bob().known_land().own_land()->empty(); });
    EXPECT_EQ(story.take_problems(), Nothing{});
    EXPECT_EQ(builder().build().standing, built.standing);

    EXPECT_EQ(builder().remove(true).problems, Nothing{});
    start();
    // What the town leaves belongs to the city again.
    story.expect("the city is whole", [this] { return bob().known_land().own_land()->front().is_whole_city(); });
    EXPECT_EQ(story.take_problems(), Nothing{});
}

TEST_F(TownStoryTest, NobodyTakesAwayATownThatIsNotThere) {
    const auto gone = builder().remove(true);
    EXPECT_EQ(gone.problems, Nothing{});
    EXPECT_EQ(gone.removed, 0U);
}

}  // namespace
}  // namespace vw::bot
