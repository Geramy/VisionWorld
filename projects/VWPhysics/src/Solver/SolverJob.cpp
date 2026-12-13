#include <VWPhysics/Solver/GroupJob.hpp>
#include <VWPhysics/Solver/GroupSolver.hpp>
#include <VWPhysics/Solver/SolverJob.hpp>
#include <VWPhysics/Solver/TouchOrder.hpp>

namespace vw::physics {

/// Takes a few groups together, small enough for the nearest memory of a processor. Which
/// groups share a chunk changes no result, because they share no things and the order
/// within each group stays the same.
void SolverJob::work(const Share& share) const {
    // 64 touches are about 40 kB.
    constexpr std::uint32_t kEnough = 64;
    thread_local TouchOrder order;
    thread_local GroupSolver solver;
    for (auto first = share.first; first < share.last;) {
        const auto first_touch = groups[first].first_touch;
        auto last = first + 1;
        while (last < share.last && groups[last].first_touch == groups[last - 1].last_touch &&
               groups[last].last_touch - first_touch <= kEnough) {
            ++last;
        }
        order.sort(touches.subspan(first_touch, groups[last - 1].last_touch - first_touch),
                   motions.size());
        GroupJob{motions, masses, manifolds, ground_manifolds, order.members(), order.touches(),
                 order.phases(), seconds, parts, bounce_speed, solver}
            .work(Seat{});
        first = last;
    }
}

}  // namespace vw::physics
