#include "../World/TestWorld.hpp"

#include <VWPhysics/Backends/Loom/AmdChip.hpp>
#include <VWPhysics/Backends/Loom/LoomBackEnd.hpp>
#include <VWPhysics/Backends/Loom/MetalChip.hpp>

#include <gtest/gtest.h>

#include <cstdlib>
#include <string>

namespace vw::physics::test {
namespace {

constexpr std::uint32_t kCount = 400;
constexpr int kSteps = 200;

/// Where tools/physics/kernels.py put the compiled kernels.
[[nodiscard]] std::string kernels() {
    const auto* folder = std::getenv("VW_KERNELS");
    return folder != nullptr ? folder : "";
}

[[nodiscard]] std::uint64_t alone() {
    auto world = world_with(Waves{3.0}, Settings{}, 2);
    drop(world, kCount, 6.0);
    for (int i = 0; i < kSteps; ++i) {
        world.step();
    }
    return Fingerprint::of(world, kCount);
}

struct Outcome {
    std::uint64_t print = 0;
    std::size_t done = 0;
    std::size_t missed = 0;
};

template <typename Chip>
[[nodiscard]] Outcome with_chip(const std::string& folder, float part,
                                std::uint32_t largest_group = IslandOrder::kLargestGroup) {
    using BackEnd = LoomBackEnd<Chip>;
    PhysicsWorld world{catalogue(), Settings{},
                       Crew{ProcessorBackEnd{2}, BackEnd{std::make_unique<Chip>(folder), largest_group}},
                       BallGravity{}, Waves{3.0}};
    world.plan().let_help(StageId::Solver, {.from = Chip::kId, .part = part});
    drop(world, kCount, 6.0);
    for (int i = 0; i < kSteps; ++i) {
        world.step();
    }
    const auto& chip = world.crew().template member<BackEnd>();
    return {Fingerprint::of(world, kCount), chip.done(), chip.missed()};
}

template <typename Chip>
class ChipSolverTest : public testing::Test {
protected:
    void SetUp() override {
        if (!LoomBackEnd<Chip>{std::make_unique<Chip>(kernels())}.is_ready()) {
            GTEST_SKIP() << "no such chip here, or VW_KERNELS names no folder with its kernels";
        }
    }
};
#ifdef __APPLE__
using Chips = testing::Types<MetalChip>;
#else
using Chips = testing::Types<AmdChip<BackEndId::LoomGfx1151>, AmdChip<BackEndId::LoomGfx1201>>;
#endif
TYPED_TEST_SUITE(ChipSolverTest, Chips);

TYPED_TEST(ChipSolverTest, GivesTheSameWorldAsTheProcessor) {
    const auto outcome = with_chip<TypeParam>(kernels(), 1.0F);
    EXPECT_EQ(outcome.print, alone());
    EXPECT_GT(outcome.done, 100U);
}

TYPED_TEST(ChipSolverTest, GivesTheSameWorldWhenItDoesHalfOfTheGroups) {
    const auto outcome = with_chip<TypeParam>(kernels(), 0.5F);
    EXPECT_EQ(outcome.print, alone());
    EXPECT_GT(outcome.done, 50U);
}

TYPED_TEST(ChipSolverTest, GivesTheSameWorldWithALaunchForEachPhase) {
    const auto outcome = with_chip<TypeParam>(kernels(), 1.0F, 0);
    EXPECT_EQ(outcome.print, alone());
    EXPECT_GT(outcome.done, 100U);
}

TEST(MissingChipTest, TheProcessorDoesItsWork) {
    const auto outcome = with_chip<AmdChip<BackEndId::LoomGfx1201>>("no such folder", 1.0F);
    EXPECT_EQ(outcome.print, alone());
    EXPECT_EQ(outcome.done, 0U);
    EXPECT_GT(outcome.missed, 0U);
}

}  // namespace
}  // namespace vw::physics::test
