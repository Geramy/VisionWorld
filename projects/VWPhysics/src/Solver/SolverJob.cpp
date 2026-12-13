#include <VWPhysics/Solver/ChunkSolver.hpp>
#include <VWPhysics/Solver/SolverJob.hpp>

namespace vw::physics {

void SolverJob::work(const Share& share) const {
    // 64 touches are about 40 kB.
    constexpr std::uint32_t kEnough = 64;
    thread_local ChunkSolver solver;
    for (auto first = share.first; first < share.last;) {
        auto last = first + 1;
        while (last < share.last &&
               groups[last].last_touch - groups[first].first_touch <= kEnough) {
            ++last;
        }
        solver.solve(*this, first, last);
        first = last;
    }
}

}  // namespace vw::physics
