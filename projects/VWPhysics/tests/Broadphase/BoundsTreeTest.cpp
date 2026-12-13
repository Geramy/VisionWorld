#include <VWPhysics/Broadphase/BoundsTree.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <random>
#include <vector>

namespace vw::physics {
namespace {

[[nodiscard]] Bounds random_box(std::mt19937& random) {
    Bounds box;
    for (int i = 0; i < 3; ++i) {
        box.low[i] = static_cast<std::int32_t>(random() % 20'000) - 10'000;
        box.high[i] = box.low[i] + 10 + static_cast<std::int32_t>(random() % 600);
    }
    return box;
}

TEST(BoundsTreeTest, FindsExactlyWhatMeetsABox) {
    std::mt19937 random{7};
    BoundsTree tree;
    std::vector<Bounds> boxes;
    std::vector<std::uint32_t> leaves;
    std::vector<bool> is_there;
    for (std::uint32_t i = 0; i < 500; ++i) {
        boxes.push_back(random_box(random));
        leaves.push_back(tree.add(boxes.back(), i));
        is_there.push_back(true);
    }
    for (int round = 0; round < 2000; ++round) {
        const auto i = random() % boxes.size();
        if (is_there[i] && round % 5 == 0) {
            tree.remove(leaves[i]);
            is_there[i] = false;
        } else {
            boxes[i] = random_box(random);
            if (is_there[i]) {
                tree.move(leaves[i], boxes[i]);
            } else {
                leaves[i] = tree.add(boxes[i], static_cast<std::uint32_t>(i));
                is_there[i] = true;
            }
        }
        if (round % 20 != 0) {
            continue;
        }
        const auto looked_at = random_box(random).grown(300);
        std::vector<std::uint32_t> expected;
        for (std::uint32_t k = 0; k < boxes.size(); ++k) {
            if (is_there[k] && boxes[k].meets(looked_at)) {
                expected.push_back(k);
            }
        }
        std::vector<std::uint32_t> found;
        tree.each_meeting(looked_at, [&found](std::uint32_t owner) { found.push_back(owner); });
        std::ranges::sort(found);
        ASSERT_EQ(found, expected);
    }
}

[[nodiscard]] Bounds moved(Bounds box, std::mt19937& random) {
    for (int i = 0; i < 3; ++i) {
        const auto way = static_cast<std::int32_t>(random() % 41) - 20;
        const auto room = static_cast<std::int32_t>(random() % 9) - 4;
        box.low[i] += way - room;
        box.high[i] = std::max(box.high[i] + way + room, box.low[i] + 1);
    }
    return box;
}

TEST(BoundsTreeTest, FindsEverythingAfterManySmallWays) {
    std::mt19937 random{11};
    BoundsTree tree;
    std::vector<Bounds> boxes;
    std::vector<std::uint32_t> leaves;
    for (std::uint32_t i = 0; i < 300; ++i) {
        boxes.push_back(random_box(random));
        leaves.push_back(tree.add(boxes.back(), i));
    }
    for (int round = 0; round < 400; ++round) {
        for (std::uint32_t i = 0; i < boxes.size(); ++i) {
            boxes[i] = moved(boxes[i], random);
            tree.move(leaves[i], boxes[i]);
            ASSERT_EQ(tree.bounds_of(leaves[i]), boxes[i]);
        }
        const auto looked_at = random_box(random).grown(300);
        std::vector<std::uint32_t> expected;
        for (std::uint32_t k = 0; k < boxes.size(); ++k) {
            if (boxes[k].meets(looked_at)) {
                expected.push_back(k);
            }
        }
        std::vector<std::uint32_t> found;
        tree.each_meeting(looked_at, [&found](std::uint32_t owner) { found.push_back(owner); });
        std::ranges::sort(found);
        ASSERT_EQ(found, expected);
    }
}

/// Counts the boxes that a search looks into, which is what a ruined tree makes many of.
[[nodiscard]] std::size_t looks(const BoundsTree& tree, const std::vector<Bounds>& boxes) {
    std::size_t count = 0;
    for (const auto& box : boxes) {
        tree.each_where([&](const Bounds& other) { ++count; return box.meets(other); },
                        [](std::uint32_t) {});
    }
    return count;
}

TEST(BoundsTreeTest, StaysGoodWhileEverythingWalks) {
    std::mt19937 random{5};
    BoundsTree walked;
    std::vector<Bounds> boxes;
    std::vector<std::array<std::int32_t, 3>> ways;
    std::vector<std::uint32_t> leaves;
    for (std::uint32_t i = 0; i < 1000; ++i) {
        boxes.push_back(random_box(random));
        leaves.push_back(walked.add(boxes.back(), i));
        auto& way = ways.emplace_back();
        for (auto& part : way) {
            part = static_cast<std::int32_t>(random() % 61) - 30;
        }
    }
    for (int round = 0; round < 1500; ++round) {
        for (std::uint32_t i = 0; i < boxes.size(); ++i) {
            for (std::size_t k = 0; k < 3; ++k) {
                if ((boxes[i].low[k] < -10'000 && ways[i][k] < 0) ||
                    (boxes[i].high[k] > 10'000 && ways[i][k] > 0)) {
                    ways[i][k] = -ways[i][k];
                }
                boxes[i].low[k] += ways[i][k];
                boxes[i].high[k] += ways[i][k];
            }
            walked.move(leaves[i], boxes[i]);
        }
    }
    BoundsTree fresh;
    for (std::uint32_t i = 0; i < boxes.size(); ++i) {
        static_cast<void>(fresh.add(boxes[i], i));
    }
    EXPECT_LT(looks(walked, boxes), 2 * looks(fresh, boxes));
}

}  // namespace
}  // namespace vw::physics
