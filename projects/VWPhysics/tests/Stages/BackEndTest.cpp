#include "../World/TestWorld.hpp"
#include "FakeChip.hpp"

#include <gtest/gtest.h>

namespace vw::physics::test {
namespace {

constexpr std::uint32_t kCount = 120;
constexpr int kSteps = 300;

/// The chip captures itself, so it has to stay where it is.
class ChipInPlace : public IBackEnd<ChipInPlace> {
public:
    static constexpr BackEndId kId = FakeChip::kId;
    static constexpr bool gives_same_bytes(StageId stage) {
        return FakeChip::gives_same_bytes(stage);
    }
    explicit ChipInPlace(int late_every) : chip_(std::make_unique<FakeChip>(late_every)) {}
    [[nodiscard]] const FakeChip& chip() const { return *chip_; }

private:
    friend class IBackEnd<ChipInPlace>;
    template <typename Job>
        requires FakeChip::kRuns<Job>
    void do_start(const Job& job, const Share& share) {
        chip_->start(job, share);
    }
    template <typename Job>
        requires FakeChip::kRuns<Job>
    [[nodiscard]] bool do_finish(const Job& job, const Share& share) {
        return chip_->finish(job, share);
    }
    std::unique_ptr<FakeChip> chip_;
};

[[nodiscard]] std::uint64_t alone() {
    auto world = world_with(Waves{3.0}, Settings{}, 1);
    drop(world, kCount, 6.0);
    for (int i = 0; i < kSteps; ++i) {
        world.step();
    }
    return Fingerprint::of(world, kCount);
}

struct Outcome {
    std::uint64_t print = 0;
    int in_time = 0;
    int late = 0;
};

/// `part` of the work goes to the chip, in every second hundredth of the steps when
/// `changes` is true.
[[nodiscard]] Outcome with_chip(float part, int late_every, bool changes) {
    PhysicsWorld world{catalogue(), Settings{},
                       Crew{ProcessorBackEnd{2}, ChipInPlace{late_every}}, BallGravity{},
                       Waves{3.0}};
    drop(world, kCount, 6.0);
    for (int i = 0; i < kSteps; ++i) {
        for (const auto stage : {StageId::PairContacts, StageId::Solver}) {
            if (changes && i / 7 % 2 == 1) {
                world.plan().leave_to_processor(stage);
            } else {
                world.plan().let_help(stage, {.from = FakeChip::kId, .part = part});
            }
        }
        world.step();
    }
    const auto& chip = world.crew().template member<ChipInPlace>().chip();
    return {Fingerprint::of(world, kCount), chip.in_time(), chip.late()};
}

TEST(BackEndTest, AnotherBackEndGivesTheSameWorld) {
    const auto outcome = with_chip(1.0F, 0, false);
    EXPECT_EQ(outcome.print, alone());
    EXPECT_GT(outcome.in_time, kSteps);
}

TEST(BackEndTest, HalfOfAStageEachGivesTheSameWorld) {
    EXPECT_EQ(with_chip(0.5F, 0, false).print, alone());
}

TEST(BackEndTest, TheBackEndMayChangeEveryFewSteps) {
    EXPECT_EQ(with_chip(0.7F, 0, true).print, alone());
}

TEST(BackEndTest, WorkThatComesTooLateHarmsNothing) {
    const auto outcome = with_chip(0.5F, 3, true);
    EXPECT_EQ(outcome.print, alone());
    EXPECT_GT(outcome.late, 10);
}

}  // namespace
}  // namespace vw::physics::test
