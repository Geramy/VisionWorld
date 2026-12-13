#include <VWPhysics/Broadphase/BoundsTree.hpp>

#include <gtest/gtest.h>

#include <algorithm>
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

}  // namespace
}  // namespace vw::physics
