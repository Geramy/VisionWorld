#include "../World/TestWorld.hpp"

#include <VWPhysics/Stages/Seat.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <thread>
#include <vector>

namespace vw::physics::test {
namespace {

/// A heap in a hollow, where nearly everything hangs together.
[[nodiscard]] std::uint64_t heap(unsigned threads, std::size_t together_above, int steps = 300) {
    constexpr std::uint32_t kCount = 400;
    auto world = world_with(Waves{6.0}, Settings{}, threads);
    world.plan().solve_together_above(together_above);
    drop(world, kCount, 6.0);
    for (int i = 0; i < steps; ++i) {
        world.step();
    }
    return Fingerprint::of(world, kCount);
}

TEST(TeamTest, HowManySolveAGroupChangesNothing) {
    constexpr std::size_t kNever = 1'000'000;
    const auto alone = heap(1, kNever);
    for (const unsigned threads : {1U, 2U, 3U, 6U}) {
        for (const std::size_t above : {std::size_t{0}, std::size_t{20}, kNever}) {
            EXPECT_EQ(heap(threads, above), alone) << threads << " threads, above " << above;
        }
    }
}

TEST(TeamTest, MoreThreadsThanCoresChangeNothing) {
    const auto many = 2 * std::thread::hardware_concurrency() + 1;
    EXPECT_EQ(heap(many, 0, 60), heap(1, 0, 60));
}

/// As a thread that has no core, or wakes up late, in a team of `team` with the others here.
void work_through(StepBoard& board, std::size_t team, std::vector<int>& values) {
    Seat seat{board, team};
    for (int step = 1; step <= 200; ++step) {
        seat.share({0, values.size()}, 1, [&values, step](const Share& some) {
            for (auto i = some.first; i < some.last; ++i) {
                values[i] = values[i] == step - 1 ? step : -1'000'000;
            }
        });
    }
}

TEST(TeamTest, NobodyWaitsForWhoDoesNotCome) {
    StepBoard board;
    std::vector<int> values(100, 0);
    std::thread helper{[&] { work_through(board, 8, values); }};
    work_through(board, 8, values);
    helper.join();
    EXPECT_EQ(values, std::vector<int>(100, 200));
}

TEST(TeamTest, WhoComesLateFindsItDone) {
    StepBoard board;
    std::vector<int> values(100, 0);
    work_through(board, 8, values);
    work_through(board, 8, values);
    EXPECT_EQ(values, std::vector<int>(100, 200));
}

}  // namespace
}  // namespace vw::physics::test
