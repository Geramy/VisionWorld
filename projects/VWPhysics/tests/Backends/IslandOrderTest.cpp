#include <VWPhysics/Backends/Loom/IslandOrder.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <set>
#include <vector>

namespace vw::physics::test {
namespace {

/// Rows of things that lie on the land and touch their neighbours.
class IslandOrderTest : public testing::Test {
protected:
    void add_row(std::uint32_t things) {
        Group group{static_cast<std::uint32_t>(touches_.size()), 0, 0, 0};
        for (std::uint32_t i = 0; i < things; ++i) {
            const auto me = motions_++;
            touches_.push_back({me, 0, manifolds_++, true, false, true, false});
            if (i > 0) {
                touches_.push_back({me - 1, me, manifolds_++, true, true, false, false});
            }
        }
        group.last_touch = static_cast<std::uint32_t>(touches_.size());
        groups_.push_back(group);
    }
    void sort(IslandOrder& order, Share share, const SpareThreads& threads = {}) {
        moving_.resize(motions_);
        SolverJob job;
        job.motions = moving_;
        job.touches = touches_;
        job.groups = groups_;
        order.sort(job, share, threads);
    }
    static void expect_each_phase_to_hold_a_thing_once(const IslandOrder& order) {
        for (const auto& phase : order.phases()) {
            std::set<std::uint32_t> seen;
            for (const auto& touch : order.touches().subspan(phase.first, phase.count)) {
                EXPECT_TRUE(!touch.is_a_free || seen.insert(touch.a).second);
                EXPECT_TRUE(!touch.is_b_free || seen.insert(touch.b).second);
            }
        }
    }

    std::vector<BodyMotion> moving_;
    std::vector<Touch> touches_;
    std::vector<Group> groups_;
    std::uint32_t motions_ = 1;
    std::uint32_t manifolds_ = 0;
};

TEST_F(IslandOrderTest, EveryTouchIsInOneIslandWithItsThings) {
    for (std::uint32_t i = 0; i < 300; ++i) {
        add_row(1 + i % 40);
    }
    IslandOrder order;
    sort(order, {0, groups_.size()});
    EXPECT_TRUE(order.fits_workgroups());
    EXPECT_GT(order.islands().size(), 1U);
    std::set<std::uint32_t> manifolds;
    for (const auto& island : order.islands()) {
        for (const auto& phase : order.phases().subspan(island.first_phase, island.phases)) {
            for (const auto& touch : order.touches().subspan(phase.first, phase.count)) {
                EXPECT_TRUE(manifolds.insert(touch.manifold).second);
                for (const auto member : {touch.a, touch.b}) {
                    EXPECT_GE(member, island.first_member);
                    EXPECT_LT(member, island.first_member + island.members);
                }
            }
        }
    }
    EXPECT_EQ(manifolds.size(), touches_.size());
    expect_each_phase_to_hold_a_thing_once(order);
}

TEST_F(IslandOrderTest, ManyThreadsGiveTheSameOrder) {
    for (std::uint32_t i = 0; i < 300; ++i) {
        add_row(1 + i % 40);
    }
    WorkerPool pool{3};
    IslandOrder alone;
    IslandOrder together;
    sort(alone, {0, groups_.size()});
    for (int round = 0; round < 20; ++round) {
        sort(together, {0, groups_.size()}, SpareThreads{&pool});
        EXPECT_TRUE(std::ranges::equal(alone.members(), together.members()));
        EXPECT_TRUE(std::ranges::equal(
            alone.touches(), together.touches(), [](const Touch& a, const Touch& b) {
                return a.manifold == b.manifold && a.a == b.a && a.b == b.b;
            }));
        EXPECT_TRUE(std::ranges::equal(
            alone.phases(), together.phases(), [](const auto& a, const auto& b) {
                return a.first == b.first && a.count == b.count;
            }));
    }
}

TEST_F(IslandOrderTest, TakesOnlyTheGroupsOfItsShare) {
    for (std::uint32_t i = 0; i < 10; ++i) {
        add_row(5);
    }
    IslandOrder order;
    sort(order, {3, 5});
    std::set<std::uint32_t> manifolds;
    for (const auto& touch : order.touches()) {
        manifolds.insert(touch.manifold);
    }
    EXPECT_EQ(manifolds.size(), 18U);
    EXPECT_EQ(*manifolds.begin(), 27U);
    EXPECT_EQ(*manifolds.rbegin(), 44U);
}

TEST_F(IslandOrderTest, AVeryLargeGroupMakesOneIslandOfAll) {
    add_row(3);
    add_row(100);
    add_row(3);
    IslandOrder order{50};
    sort(order, {0, groups_.size()});
    EXPECT_FALSE(order.fits_workgroups());
    EXPECT_EQ(order.islands().size(), 1U);
    EXPECT_EQ(order.touches().size(), touches_.size());
    expect_each_phase_to_hold_a_thing_once(order);
    sort(order, {0, 1});
    EXPECT_TRUE(order.fits_workgroups());
}

}  // namespace
}  // namespace vw::physics::test
