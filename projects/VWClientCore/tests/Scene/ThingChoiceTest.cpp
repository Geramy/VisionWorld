#include "SceneFixture.hpp"

#include <VWClientCore/Scene/ThingChoice.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

class ThingChoiceTest : public SceneFixture {
protected:
    ThingChoiceTest() {
        (void)list_.models().add(kBall);
        (void)list_.models().add({.state = 0});
        for (std::uint32_t i = 0; i < 200; ++i) {
            auto thing = at(static_cast<float>(i * 37 % 100) - 50, 0, -static_cast<float>(i * 61 % 90), i);
            thing.model = i % 3 == 0 ? 1 : 0;
            thing.size = avatar::Vector3{1, 1, 1} * (0.01F + 0.02F * static_cast<float>(i % 50));
            things_.push_back(thing);
        }
    }

    /// Of all that is drawn.
    std::vector<std::uint32_t> records(const Instances& seen) {
        std::vector<std::uint32_t> all;
        for (const auto& one : seen) {
            all.push_back(one.record);
        }
        std::ranges::sort(all);
        return all;
    }

    std::vector<SceneThing> things_;
};

TEST_F(ThingChoiceTest, WhoWalksSeesWhatSomebodySeesWhoJustCame) {
    list_.fill(list_.add(), things_);
    for (int step = 0; step < 400; ++step) {
        const avatar::Vector3 viewer{0.03F * static_cast<float>(step), 0, 20 - 0.1F * static_cast<float>(step)};
        const auto seen = look(view(viewer));
        const auto drawn = records(seen);
        ASSERT_EQ(std::ranges::adjacent_find(drawn), drawn.end()) << "something is drawn twice";
        std::vector<bool> is_drawn(things_.size(), false);
        for (const auto& group : list_.groups()) {
            for (auto i = group.first; i < group.first + group.count; ++i) {
                const auto& thing = things_[seen[i].record];
                is_drawn[seen[i].record] = true;
                ASSERT_EQ(thing.model, group.model);
                const auto& model = list_.models().at(group.model);
                const auto way = thing.place - viewer;
                const auto metres = std::max(
                    std::hypot(way.x, way.y, way.z) - thing.size.x * std::sqrt(3.0F) / 2, 0.1F);
                const auto pixels = thing.size.x * kPixels / metres;
                const auto triangle = [&](std::size_t level) {
                    return model.triangle_areas[level] * pixels * pixels / 2;
                };
                constexpr float kAllowed = 1.1F * 1.1F;
                if (group.level + 1 < model.levels) {
                    EXPECT_GE(triangle(group.level) * kAllowed, 8.0F);
                }
                if (group.level > 0) {
                    EXPECT_LE(triangle(group.level - 1), 8.0F * kAllowed);
                }
            }
        }
        for (std::size_t i = 0; i < things_.size(); ++i) {
            const auto way = things_[i].place - viewer;
            const auto pixels = things_[i].size.x * kPixels / std::hypot(way.x, way.y, way.z);
            const bool is_well_inside = -way.z > 1 && std::abs(way.x) < -way.z;
            if (is_drawn[i]) {
                EXPECT_GT(pixels, 1.5F / 1.1F);
            } else if (is_well_inside) {
                EXPECT_LT(pixels, 1.5F * 1.1F);
            }
        }
    }
}

TEST_F(ThingChoiceTest, AChangedThingShowsAtOnce) {
    const auto cell = list_.add();
    list_.fill(cell, things_);
    const auto before = records(look());
    ASSERT_EQ(records(look()), before);
    const auto one = before[before.size() / 2];
    list_.hide(cell, one, true);
    EXPECT_FALSE(std::ranges::binary_search(records(look()), one));
    list_.hide(cell, one, false);
    EXPECT_EQ(records(look()), before);

    auto changed = things_;
    changed[one].color = 0x12'34'56;
    changed[one].place.y += 0.1F;
    list_.fill(cell, changed);
    const auto seen = look();
    const auto found = std::ranges::find(seen, one, &SceneInstance::record);
    ASSERT_NE(found, seen.end());
    EXPECT_EQ(found->color, 0x12'34'56U);
    EXPECT_EQ(found->place, changed[one].place);

    changed[one].model = 1 - changed[one].model;
    list_.fill(cell, changed);
    const auto other = look();
    for (const auto& group : list_.groups()) {
        for (auto i = group.first; i < group.first + group.count; ++i) {
            EXPECT_EQ(changed[other[i].record].model, group.model);
        }
    }
}

TEST_F(ThingChoiceTest, AChoiceIsMadeAgainOnlyAfterSomeWay) {
    ThingChoice choice;
    const auto& models = list_.models();
    const ThingChoice::Thing ball{.model = 0, .metres = 27.0F, .radius = 0.866F, .longest_side = 1, .scale = 1};
    EXPECT_FALSE(choice.is_good({{}, kPixels})) << "nothing has been chosen";
    choice.forget();
    choice.begin({{}, kPixels});
    choice.take(0, ball, models);
    choice.finish();
    EXPECT_TRUE(choice.is_good({{1, 0, 0}, kPixels}));
    EXPECT_TRUE(choice.is_good({{0, 0, -1}, kPixels * 1.005F}));
    EXPECT_FALSE(choice.is_good({{0, 0, 10}, kPixels}));
    EXPECT_FALSE(choice.is_good({{}, kPixels * 1.1F}));
    choice.expire();
    EXPECT_FALSE(choice.is_good({{}, kPixels}));
}

}  // namespace
}  // namespace vw::client
