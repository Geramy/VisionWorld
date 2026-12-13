#include "SceneFixture.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace vw::client {
namespace {

class SceneListTest : public SceneFixture {
protected:
    SceneListTest() { (void)list_.models().add(kBall); }

    static constexpr float kRadius = 0.866'026F;
};

TEST_F(SceneListTest, NothingIsLostThatOnlyOneEyeSees) {
    const auto cell = list_.add();
    constexpr float kAhead = 10.0F;
    // The ball around it touches the side of the view of the right eye only.
    const auto edge = kAhead * kWidth + kRadius * std::sqrt(2.0F);
    for (const auto side : {-1.0F, 1.0F}) {
        const std::vector things{at(side * (edge + kEye - 0.01F), 0, -kAhead, 1),
                                 at(side * (edge + kEye + 0.01F), 0, -kAhead, 2)};
        list_.fill(cell, things);
        const auto seen = look();
        ASSERT_EQ(seen.size(), 1U);
        EXPECT_EQ(seen[0].record, 1U);
        EXPECT_GT(std::abs(seen[0].place.x) - kRadius * std::sqrt(2.0F), kAhead * kWidth - kEye)
            << "the other eye cannot see it";
    }
}

TEST_F(SceneListTest, NothingBehindTheEyesIsDrawn) {
    const std::vector things{at(0, 0, 5), at(0, 0, -5, 7), at(0, 50, -5), at(0, 0, 0.2F, 8)};
    list_.fill(list_.add(), things);
    const auto seen = look();
    ASSERT_EQ(seen.size(), 2U);
    EXPECT_EQ(seen[0].record, 7U);
    EXPECT_EQ(seen[1].record, 8U) << "the player stands in it";
}

TEST_F(SceneListTest, WhatIsTooSmallToSeeIsLeftOut) {
    auto near = at(0, 0, -100, 1);
    auto far = at(0, 0, -150, 2);
    near.size = far.size = {0.1F, 0.1F, 0.1F};
    list_.fill(list_.add(), std::vector{near, far});
    const auto seen = look();
    ASSERT_EQ(seen.size(), 1U);
    EXPECT_EQ(seen[0].record, 1U) << "1.95 pixels, and the other one 1.3";
}

TEST_F(SceneListTest, AModelIsHeldByItsOwnBoxHoweverItIsTurned) {
    // Its place is at its feet, and it lies on its side to the left.
    const auto model = list_.models().add({.state = 0, .low = {-0.1F, 0, -0.1F}, .high = {0.1F, 4, 0.1F}});
    auto pole = at(12, 0, -10);
    pole.model = model;
    const auto cell = list_.add();
    list_.fill(cell, std::vector{pole});
    EXPECT_EQ(look().size(), 1U) << "its middle is 2 m up, so the ball around it is in view";
    pole.place.x = 14;
    list_.fill(cell, std::vector{pole});
    EXPECT_TRUE(look().empty());
    pole.turn = {0, 0, std::sqrt(0.5F), std::sqrt(0.5F)};
    list_.fill(cell, std::vector{pole});
    EXPECT_EQ(look().size(), 1U);
}

TEST_F(SceneListTest, GroupsFollowOneAnotherByStateAndHoldAllThings) {
    auto& models = list_.models();
    (void)models.add({.state = 2});
    (void)models.add({.state = 1});
    std::vector<SceneThing> things;
    for (std::uint32_t i = 0; i < 300; ++i) {
        auto thing = at(0, 0, -2.0F - static_cast<float>(i % 100), i);
        thing.model = i % 3;
        things.push_back(thing);
    }
    list_.fill(list_.add(), things);
    const auto seen = look();
    ASSERT_EQ(seen.size(), things.size());
    std::size_t next = 0;
    std::uint32_t state = 0;
    for (const auto& group : list_.groups()) {
        EXPECT_EQ(group.first, next);
        next += group.count;
        EXPECT_GE(models.at(group.model).state, state);
        state = models.at(group.model).state;
        for (auto i = group.first; i < next; ++i) {
            EXPECT_EQ(things[seen[i].record].model, group.model);
            EXPECT_EQ(seen[i].place, things[seen[i].record].place);
        }
    }
    EXPECT_EQ(next, seen.size());
    EXPECT_EQ(list_.groups().size(), 5U) << "three levels of the ball, and two models with one";
}

TEST_F(SceneListTest, ACellTakesItsThingsAlongAndTurnsThem) {
    const auto cell = list_.add();
    // 8 m to the right of the corner, and 3 m long in that direction.
    auto plank = at(8, 0, 0);
    plank.size = {3, 0.1F, 0.1F};
    list_.fill(cell, std::vector{plank});
    EXPECT_TRUE(look().empty()) << "beside the viewer";
    const auto half = std::sqrt(0.5F);
    const avatar::Rotation left{0, half, 0, half};
    list_.place(cell, {.place = {0.5F, 1, 0}, .turn = left});
    const auto seen = look();
    ASSERT_EQ(seen.size(), 1U) << "now it is ahead";
    EXPECT_NEAR(seen[0].place.x, 0.5F, 1e-5F);
    EXPECT_NEAR(seen[0].place.y, 1.0F, 1e-5F);
    EXPECT_NEAR(seen[0].place.z, -8.0F, 1e-5F);
    EXPECT_EQ(seen[0].turn, left);
    EXPECT_EQ(look(view({0.5F, 1, -20})).size(), 0U) << "behind the viewer";
    list_.place(cell, {.place = {-8, 0, -30}, .turn = {}});
    const auto moved = look();
    ASSERT_EQ(moved.size(), 1U);
    EXPECT_EQ(moved[0].place, (avatar::Vector3{0, 0, -30}));
}

TEST_F(SceneListTest, WhatIsNearIsKnownAlsoBehindTheViewer) {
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

TEST_F(SceneListTest, ABlockSaysWhenWhatWasWorkedOutForItIsOld) {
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

TEST_F(SceneListTest, ABlockKnowsWhetherItAndAllAroundItAreOutOfView) {
    list_.fill(list_.add(), std::vector{at(0, 0, 5, 1)});
    (void)look();
    list_.each_block_near(10, [&](std::size_t, const ThingBlock& block, const CellSight& sight) {
        EXPECT_FALSE(block.may_see_around(sight, 0.5F));
        EXPECT_TRUE(block.may_see_around(sight, 20.0F));
    });
}

TEST_F(SceneListTest, NearCellsComeFirstAndTheSameViewGivesTheSameOrder) {
    for (const auto metres : {60.0F, 5.0F, 40.0F, 20.0F}) {
        list_.fill(list_.add(),
                   std::vector{at(0, 0, -metres, static_cast<std::uint32_t>(metres)), at(1, 0, -metres, 1)});
    }
    const auto first = look();
    const auto again = look();
    ASSERT_EQ(first.size(), 8U);
    for (const auto& group : list_.groups()) {
        EXPECT_TRUE(std::is_sorted(first.begin() + static_cast<std::ptrdiff_t>(group.first),
                                   first.begin() + static_cast<std::ptrdiff_t>(group.first + group.count),
                                   [](const auto& a, const auto& b) { return a.place.z > b.place.z; }));
    }
    for (std::size_t i = 0; i < first.size(); ++i) {
        EXPECT_EQ(first[i].record, again[i].record);
    }
}

TEST_F(SceneListTest, WhatIsHiddenOrRemovedIsNotDrawn) {
    const auto cell = list_.add();
    const std::vector<SceneThing> many(130, at(0, 0, -5));
    list_.fill(cell, many);
    list_.hide(cell, 129, true);
    EXPECT_EQ(look().size(), 129U);
    list_.hide(cell, 129, false);
    EXPECT_EQ(look().size(), 130U);
    list_.fill(cell, std::span{many}.first(3));
    EXPECT_EQ(look().size(), 3U);
    list_.remove(cell);
    EXPECT_TRUE(look().empty());
    EXPECT_TRUE(list_.groups().empty());
    EXPECT_EQ(list_.add(), cell) << "the number is used again";
    EXPECT_TRUE(look().empty());
}

}  // namespace
}  // namespace vw::client
