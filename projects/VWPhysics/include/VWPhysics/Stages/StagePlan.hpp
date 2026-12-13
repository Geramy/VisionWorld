#pragma once

#include <VWPhysics/Stages/IBackEnd.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <limits>

namespace vw::physics {

/// Says who does how much of each stage. It can change between any two steps, as all that the
/// world remembers belongs to the world. At first the processor does everything.
class StagePlan {
public:
    /// How much another back end does, and from how many units on that was measured to be
    /// faster, the way there and back included. It stops only below `back_below`, so that
    /// nothing goes to and fro.
    struct Help {
        BackEndId from = BackEndId::Processor;
        /// 1 for all of it.
        float part = 1.0F;
        std::size_t go_above = 0;
        std::size_t back_below = 0;
        bool is_on = false;
    };

    /// At most one helper of each kind for a stage. Everything that is left over stays with
    /// the processor, also what a helper cannot do.
    void let_help(StageId stage, const Help& help) {
        at(stage)[static_cast<std::size_t>(help.from)] = help;
    }
    void leave_to_processor(StageId stage) { at(stage) = {}; }

    /// Groups with more touches than this are solved one after the other, each by all threads
    /// together. It changes no result. At first it is off: on a machine whose cores are all
    /// busy it is slower, because a colour ends only with its last piece.
    void solve_together_above(std::size_t touches) { together_above_ = touches; }
    [[nodiscard]] std::size_t together_above() const { return together_above_; }

    /// How many of `units` the back end gets this time.
    [[nodiscard]] std::size_t units_for(StageId stage, BackEndId back_end, std::size_t units) {
        auto& help = at(stage)[static_cast<std::size_t>(back_end)];
        if (help.from != back_end || back_end == BackEndId::Processor) {
            return 0;
        }
        help.is_on = units > 0 && (help.is_on ? units >= help.back_below : units > help.go_above);
        const auto part = std::clamp(help.part, 0.0F, 1.0F);
        return help.is_on ? static_cast<std::size_t>(static_cast<double>(units) * part) : 0;
    }

private:
    using Helpers = std::array<Help, kBackEnds>;

    [[nodiscard]] Helpers& at(StageId stage) { return helpers_[static_cast<std::size_t>(stage)]; }

    std::array<Helpers, kStages> helpers_{};
    std::size_t together_above_ = std::numeric_limits<std::size_t>::max();
};

}  // namespace vw::physics
