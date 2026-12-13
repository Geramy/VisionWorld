#pragma once

#include <VWPhysics/Solver/BodyMotion.hpp>
#include <VWPhysics/Solver/ContactBatch.hpp>
#include <VWPhysics/Solver/GroupJob.hpp>

#include <cstddef>
#include <vector>

namespace vw::physics {

/// Does a GroupJob, alone or as a team. Each step is cut into small ones, after Macklin and
/// others, Small Steps in Physics Simulation (2019). How many do it changes no result,
/// because the touches of a phase share nothing that can be pushed.
class GroupSolver {
public:
    /// Every seat of a team calls this with the same job.
    void solve(const GroupJob& job, Seat& seat);

private:
    /// The batches of one phase.
    struct Run {
        Share batches;
        std::size_t first_touch = 0;
        std::size_t last_touch = 0;
        bool is_in_turn = false;
    };

    void make_room(const GroupJob& job);
    void take_motions(const GroupJob& job, Seat& seat);
    void fill_batches(const GroupJob& job, Seat& seat);
    void run_parts(const GroupJob& job, Seat& seat);
    void put_back(const GroupJob& job, Seat& seat);

    /// Calls `use(batch, lane, touch)` for every touch of all batches, in any order.
    template <typename Use>
    void each_touch(const GroupJob& job, Seat& seat, Use&& use);
    /// Calls `use(batch)` phase by phase, each when the one before is done.
    template <typename Use>
    void each_batch(Seat& seat, Use&& use);
    /// Calls `use(i)` for every member but the first, which never moves.
    template <typename Use>
    void each_member(Seat& seat, Use&& use);

    std::vector<BodyMotion> motions_;
    std::vector<BodyMass> masses_;
    std::vector<ContactBatch> batches_;
    std::vector<Run> runs_;
};

}  // namespace vw::physics
