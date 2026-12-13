#pragma once

#include <VWPhysics/Backends/SpareThreads.hpp>
#include <VWPhysics/Backends/Loom/ChipArray.hpp>
#include <VWPhysics/Backends/Loom/IslandOrder.hpp>
#include <VWPhysics/Backends/Loom/SolverPass.hpp>
#include <VWPhysics/Solver/SolverJob.hpp>
#include <VWPhysics/Stages/Share.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <span>

namespace vw::physics {

/// Solves touches on a chip, with the kernels in kernels/Solver. The order of touches within a
/// group is the same as on the processor, and so are the bytes.
class ChipSolver {
public:
    /// See IslandOrder.
    explicit ChipSolver(std::uint32_t largest_group = IslandOrder::kLargestGroup)
        : order_(largest_group) {}

    void take_threads(const SpareThreads& threads) { threads_ = threads; }

    template <typename Chip>
    [[nodiscard]] bool load(Chip& chip) {
        constexpr std::array kNames{"SolverMembers", "SolverRows",   "SolverGain",
                                    "SolverStart",   "SolverSolve",  "SolverMove",
                                    "SolverBounce",  "SolverFinish", "SolverLeave",
                                    "SolverIslands1024"};
        static_assert(kNames.size() == kKernels);
        for (std::size_t i = 0; i < kKernels; ++i) {
            kernels_[i] = chip.load(kNames[i]);
            if (kernels_[i] == KernelId::None) {
                return false;
            }
        }
        return true;
    }

    template <typename Chip>
    [[nodiscard]] bool start(Chip& chip, const SolverJob& job, const Share& share) {
        order_.sort(job, share, threads_);
        if (order_.touches().empty() || !give(chip, job) || !make_room(chip)) {
            return false;
        }
        launch_all(chip, job);
        chip.send();
        return true;
    }

    /// After the chip has finished.
    [[nodiscard]] bool write(const SolverJob& job) const;

private:
    enum Kernel : std::size_t { Members, Rows, Gain, Start, Solve, Move, Bounce, Finish, Leave,
                                Islands };
    static constexpr std::size_t kKernels = 10;
    static constexpr std::uint32_t kIslandLanes = 1024;
    static constexpr auto kIn = MemoryUse::FromProcessor;
    static constexpr auto kOwn = MemoryUse::OnlyChip;
    static constexpr auto kOut = MemoryUse::ToProcessor;

    /// The first two ranges are all members and all touches.
    static constexpr std::size_t kPhases = 2;
    using Range = IslandOrder::Range;
    using Four = std::array<float, 4>;
    /// What a step leaves behind for one touch.
    struct Left {
        Four pressed;
        Four strongest;
        Four apart;
        Real3 dragged;
        float twisted;
    };

    template <typename Chip>
    [[nodiscard]] bool give(Chip& chip, const SolverJob& job) {
        const auto touches = order_.touches();
        const auto members = order_.members();
        return touches_.make_room(chip, touches.size()) &&
               manifolds_.make_room(chip, touches.size()) &&
               motions_.make_room(chip, members.size()) &&
               masses_.make_room(chip, members.size()) &&
               ranges_.make_room(chip, kPhases + order_.phases().size()) &&
               islands_.make_room(chip, order_.islands().size()) && passes_.make_room(chip, 2) &&
               fill(job);
    }
    [[nodiscard]] bool fill(const SolverJob& job);

    template <typename Chip>
    [[nodiscard]] bool make_room(Chip& chip) {
        const auto touches = order_.touches().size();
        const auto members = order_.members().size();
        return speeds_.make_room(chip, members * 2) && ways_.make_room(chip, members * 2) &&
               eases_.make_room(chip, members * 2) && gains_.make_room(chip, members * 2) &&
               links_.make_room(chip, touches) && heads_.make_room(chip, touches * 4) &&
               points_.make_room(chip, touches * 4) && point_masses_.make_room(chip, touches) &&
               pressed_.make_room(chip, touches) && rubbed_.make_room(chip, touches) &&
               aparts_.make_room(chip, touches * 2) && strongest_.make_room(chip, touches) &&
               rolled_.make_room(chip, touches) && left_.make_room(chip, touches) &&
               moved_.make_room(chip, members);
    }

    template <typename Chip>
    void run(Chip& chip, Kernel kernel, std::size_t count,
             std::initializer_list<ChipMemory> memory) const {
        chip.launch(kernels_[kernel], {memory.begin(), memory.size()}, count);
    }

    template <typename Chip>
    void launch_all(Chip& chip, const SolverJob& job) const {
        const auto touches = order_.touches().size();
        const auto members = order_.members().size();
        run(chip, Members, members,
            {ranges_.from(0), motions_.memory(), masses_.memory(), speeds_.memory(),
             ways_.memory(), eases_.memory(), gains_.memory()});
        run(chip, Rows, touches,
            {ranges_.from(1), touches_.memory(), manifolds_.memory(), speeds_.memory(),
             eases_.memory(), gains_.memory(), links_.memory(), heads_.memory(),
             points_.memory(), point_masses_.memory(), pressed_.memory(), rubbed_.memory(),
             aparts_.memory(), strongest_.memory(), rolled_.memory()});
        if (order_.fits_workgroups()) {
            chip.launch_groups(
                kernels_[Islands],
                std::array{islands_.memory(), ranges_.from(kPhases), passes_.memory(),
                           links_.memory(), heads_.memory(), points_.memory(),
                           point_masses_.memory(), pressed_.memory(), rubbed_.memory(),
                           strongest_.memory(), rolled_.memory(), aparts_.memory(),
                           eases_.memory(), gains_.memory(), ways_.memory(), speeds_.memory()},
                {static_cast<std::uint32_t>(order_.islands().size()), kIslandLanes});
        } else {
            launch_phases(chip, job.parts);
        }
        run(chip, Finish, touches,
            {ranges_.from(1), heads_.memory(), pressed_.memory(), strongest_.memory(),
             aparts_.memory(), rubbed_.memory(), left_.memory()});
        run(chip, Leave, members,
            {ranges_.from(0), speeds_.memory(), ways_.memory(), moved_.memory()});
    }

    template <typename Chip>
    void launch_phases(Chip& chip, int parts) const {
        const auto phases = order_.phases();
        const auto members = order_.members().size();
        for (int part = 0; part < parts; ++part) {
            run(chip, Gain, members,
                {ranges_.from(0), passes_.from(0), gains_.memory(), speeds_.memory()});
            for (std::size_t i = 0; i < phases.size(); ++i) {
                run(chip, Start, phases[i].count,
                    {ranges_.from(kPhases + i), links_.memory(), heads_.memory(), points_.memory(),
                     pressed_.memory(), rubbed_.memory(), rolled_.memory(), eases_.memory(),
                     speeds_.memory()});
            }
            solve_once(chip, 0);
            run(chip, Move, members,
                {ranges_.from(0), passes_.from(0), speeds_.memory(), ways_.memory()});
            solve_once(chip, 1);
        }
        for (std::size_t i = 0; i < phases.size(); ++i) {
            run(chip, Bounce, phases[i].count,
                {ranges_.from(kPhases + i), passes_.from(0), links_.memory(), heads_.memory(),
                 points_.memory(), point_masses_.memory(), pressed_.memory(),
                 strongest_.memory(), aparts_.memory(), eases_.memory(), speeds_.memory()});
        }
    }

    template <typename Chip>
    void solve_once(Chip& chip, std::size_t pass) const {
        const auto phases = order_.phases();
        for (std::size_t i = 0; i < phases.size(); ++i) {
            run(chip, Solve, phases[i].count,
                {ranges_.from(kPhases + i), passes_.from(pass), links_.memory(), heads_.memory(),
                 points_.memory(), point_masses_.memory(), pressed_.memory(), rubbed_.memory(),
                 strongest_.memory(), rolled_.memory(), eases_.memory(), ways_.memory(),
                 speeds_.memory()});
        }
    }

    std::array<KernelId, kKernels> kernels_{};
    SpareThreads threads_;
    IslandOrder order_;

    ChipArray<Touch, kIn> touches_;
    ChipArray<Manifold, kIn> manifolds_;
    ChipArray<BodyMotion, kIn> motions_;
    ChipArray<BodyMass, kIn> masses_;
    ChipArray<Range, kIn> ranges_;
    ChipArray<IslandOrder::Island, kIn> islands_;
    ChipArray<SolverPass, kIn> passes_;

    ChipArray<Four, kOwn> speeds_;
    ChipArray<Four, kOwn> ways_;
    ChipArray<Four, kOwn> eases_;
    ChipArray<Four, kOwn> gains_;
    ChipArray<Four, kOwn> links_;
    ChipArray<Four, kOwn> heads_;
    ChipArray<Four, kOwn> points_;
    ChipArray<Four, kOwn> point_masses_;
    ChipArray<Four, kOwn> pressed_;
    ChipArray<Four, kOwn> rubbed_;
    ChipArray<Four, kOwn> aparts_;
    ChipArray<Four, kOwn> strongest_;
    ChipArray<Four, kOwn> rolled_;

    ChipArray<Left, kOut> left_;
    ChipArray<BodyMotion, kOut> moved_;
};

}  // namespace vw::physics
