#include "SceneFixture.hpp"

#include <cstdint>
#include <utility>
#include <vector>

namespace vw::client {
namespace {

/// What others keep for a block of things, and when it is old.
class SceneBlocksTest : public SceneFixture {
protected:
    SceneBlocksTest() { (void)list_.models().add(kBall); }
};

TEST_F(SceneBlocksTest, WhatIsNearIsKnownAlsoBehindTheViewer) {
    const auto behind = list_.add();
    const auto far = list_.add();
    list_.fill(behind, std::vector{at(0, 0, 5, 1), at(0, 0, 6, 2)});
    list_.fill(far, std::vector{at(0, 0, 12, 3)});
    list_.hide(behind, 1, true);
    (void)look();
    int blocks = 0;
    list_.each_block_near(10, [&](std::size_t number, const ThingBlock& block, const CellSight&) {
        ++blocks;
        EXPECT_LT(number, list_.block_count());
        ASSERT_EQ(block.count(), 2U);
        EXPECT_EQ(block.instance(0).record, 1U);
        EXPECT_FALSE(block.is_hidden(0));
        EXPECT_TRUE(block.is_hidden(1));
    });
    EXPECT_EQ(blocks, 1);
}

TEST_F(SceneBlocksTest, ABlockSaysWhenWhatWasWorkedOutForItIsOld) {
    const auto cell = list_.add();
    const std::vector things{at(0, 0, 5, 1), at(0, 0, 6, 2)};
    list_.fill(cell, things);
    const auto numbers = [&] {
        (void)look();
        std::pair<std::uint32_t, std::uint32_t> found;
        list_.each_block_near(10, [&](std::size_t, const ThingBlock& block, const CellSight&) {
            found = {block.filled(), block.stood()};
        });
        return found;
    };
    const auto first = numbers();
    EXPECT_EQ(numbers(), first);
    list_.hide(cell, 1, false);
    EXPECT_EQ(numbers(), first) << "it was not hidden before either";
    list_.hide(cell, 1, true);
    const auto hidden = numbers();
    EXPECT_NE(hidden.first, first.first);
    EXPECT_EQ(hidden.second, first.second);
    list_.place(cell, {.place = {1, 0, 0}, .turn = {}});
    const auto moved = numbers();
    EXPECT_EQ(moved.first, hidden.first);
    EXPECT_NE(moved.second, hidden.second);
    list_.fill(cell, things);
    EXPECT_NE(numbers().first, moved.first);
}

TEST_F(SceneBlocksTest, AChangeOfACellLeavesBlocksAloneThatAreStillTheSame) {
    const auto numbers = [&] {
        (void)look();
        std::vector<std::pair<std::uint32_t, std::uint32_t>> found;
        list_.each_block_near(100, [&](std::size_t, const ThingBlock& block, const CellSight&) {
            found.emplace_back(block.filled(), block.owner());
        });
        return found;
    };
    const auto cell = list_.add();
    std::vector<SceneThing> things;
    for (std::uint32_t i = 0; i < 150; ++i) {
        things.push_back(at(0, 0, -5, i));
    }
    list_.change(cell, things);
    const auto first = numbers();
    ASSERT_EQ(first.size(), 3U);
    list_.change(cell, things);
    EXPECT_EQ(numbers(), first);

    things[70].color = 1;
    things.push_back(at(0, 0, -5, 150));
    list_.change(cell, things);
    const auto painted = numbers();
    EXPECT_EQ(painted[0], first[0]);
    EXPECT_NE(painted[1], first[1]);
    EXPECT_NE(painted[2], first[2]);
    EXPECT_EQ(look().size(), 151U);

    list_.hide(cell, 3, true);
    EXPECT_EQ(look().size(), 150U);
    list_.change(cell, things);
    EXPECT_EQ(look().size(), 151U) << "what was hidden shows again, as after fill()";

    // The same things in another cell may stand on other ground.
    list_.remove(cell);
    list_.change(list_.add(), things);
    for (const auto& [filled, owner] : numbers()) {
        for (const auto& before : painted) {
            EXPECT_NE(filled, before.first);
        }
    }
}

TEST_F(SceneBlocksTest, ABlockKnowsWhetherItAndAllAroundItAreOutOfView) {
    list_.fill(list_.add(), std::vector{at(0, 0, 5, 1)});
    (void)look();
    list_.each_block_near(10, [&](std::size_t, const ThingBlock& block, const CellSight& sight) {
        EXPECT_FALSE(block.may_see_around(sight, 0.5F));
        EXPECT_TRUE(block.may_see_around(sight, 20.0F));
    });
}

}  // namespace
}  // namespace vw::client
