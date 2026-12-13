#pragma once

#include <VWPhysics/Backends/SpareThreads.hpp>
#include <VWPhysics/Solver/SolverJob.hpp>
#include <VWPhysics/Solver/TouchOrder.hpp>
#include <VWPhysics/Stages/Share.hpp>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace vw::physics {

/// Puts the groups of a share into islands: a few whole groups that one workgroup of a chip
/// solves from beginning to end. What comes out for a group does not depend on its island.
class IslandOrder {
public:
    /// Where a workgroup is no longer faster than a launch for each phase.
    static constexpr std::uint32_t kLargestGroup = 32'768;

    /// `largest_group` is how many touches a group may have to be solved by one workgroup.
    explicit IslandOrder(std::uint32_t largest_group = kLargestGroup)
        : largest_group_(largest_group) {}

    /// The layouts are those of the kernels.
    struct Island {
        std::uint32_t first_member = 0;
        std::uint32_t members = 0;
        std::uint32_t first_phase = 0;
        std::uint32_t phases = 0;
    };
    struct Range {
        std::uint32_t first = 0;
        std::uint32_t count = 0;
        std::uint32_t unused[2] = {};
    };

    void sort(const SolverJob& job, const Share& share, const SpareThreads& threads = {});

    /// False when a group is so large that one workgroup would take too long with it. Then
    /// all of them are one island, and each phase should be a launch of its own.
    [[nodiscard]] bool fits_workgroups() const { return fits_; }
    /// The motion of each member, 0 for what never moves.
    [[nodiscard]] std::span<const std::uint32_t> members() const { return members_; }
    [[nodiscard]] std::span<const Touch> touches() const { return touches_; }
    [[nodiscard]] std::span<const Range> phases() const { return phases_; }
    [[nodiscard]] std::span<const Island> islands() const { return islands_; }

private:
    /// The touches that become one island, and what TouchOrder makes of them.
    struct Piece {
        std::uint32_t first_touch = 0;
        std::uint32_t last_touch = 0;
        std::vector<std::uint32_t> members;
        std::vector<Range> phases;
        Island island;
    };

    [[nodiscard]] static std::uint32_t touches_for_one(std::uint32_t all);
    void cut(std::span<const Group> groups);
    void sort(Piece& piece, TouchOrder& order, const SolverJob& job);
    void add_up();
    void join(const Piece& piece);

    std::uint32_t largest_group_;
    /// One for each thread.
    std::vector<TouchOrder> orders_;
    /// Only the first `piece_count_` are of this step. The others keep their memory.
    std::vector<Piece> pieces_;
    std::size_t piece_count_ = 0;
    std::vector<std::uint32_t> members_;
    std::vector<Touch> touches_;
    std::vector<Range> phases_;
    std::vector<Island> islands_;
    bool fits_ = true;
};

}  // namespace vw::physics
