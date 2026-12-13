#pragma once

#include <VWPhysics/Backends/SpareThreads.hpp>
#include <VWPhysics/Backends/Loom/ChipSolver.hpp>
#include <VWPhysics/Stages/IBackEnd.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>

namespace vw::physics {

/// Runs stages on a graphics chip, with kernels written in Loom. They are one source for all
/// chips, see projects/VWPhysics/kernels. It does nothing until a plan lets it help.
template <typename Chip>
class LoomBackEnd : public IBackEnd<LoomBackEnd<Chip>> {
public:
    static constexpr BackEndId kId = Chip::kId;
    static constexpr bool gives_same_bytes(StageId stage) { return stage == StageId::Solver; }

    explicit LoomBackEnd(std::unique_ptr<Chip> chip,
                         std::uint32_t largest_group = IslandOrder::kLargestGroup)
        : chip_(std::move(chip)), solver_(largest_group) {
        is_ready_ = chip_ != nullptr && chip_->is_ready() && solver_.load(*chip_);
    }

    /// Who helps with packing and unpacking.
    void take_threads(const SpareThreads& threads) { solver_.take_threads(threads); }

    /// False on a machine without the chip, or without its kernels.
    [[nodiscard]] bool is_ready() const { return is_ready_; }
    [[nodiscard]] std::size_t done() const { return done_; }
    [[nodiscard]] std::size_t missed() const { return missed_; }
    /// What the chip itself worked since the last call, by its own clock.
    [[nodiscard]] double take_milliseconds() { return std::exchange(milliseconds_, 0.0); }

private:
    friend class IBackEnd<LoomBackEnd<Chip>>;

    void do_start(const SolverJob& job, const Share& share) {
        is_started_ = is_ready_ && chip_->is_idle() && solver_.start(*chip_, job, share);
    }
    [[nodiscard]] bool do_finish(const SolverJob& job, const Share&) {
        const bool is_done = is_started_ && chip_->finish() && solver_.write(job);
        ++(is_done ? done_ : missed_);
        if (is_done) {
            milliseconds_ += chip_->milliseconds();
        }
        return is_done;
    }

    std::unique_ptr<Chip> chip_;
    ChipSolver solver_;
    double milliseconds_ = 0.0;
    std::size_t done_ = 0;
    std::size_t missed_ = 0;
    bool is_started_ = false;
    bool is_ready_ = false;
};

}  // namespace vw::physics
