#pragma once

#include <VWPhysics/Solver/ContactBatch.hpp>
#include <VWPhysics/Solver/SolverJob.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::physics {

/// Solves a few groups together, small enough for the nearest memory of a processor. Each
/// step is cut into small ones, after Macklin and others, Small Steps in Physics Simulation
/// (2019). Which groups share a chunk changes no result, because they share no things and
/// the order within each group stays the same.
class ChunkSolver {
public:
    void solve(const SolverJob& job, std::size_t first_group, std::size_t last_group);

private:
    /// Touches of one colour share nothing that can be pushed. Those of two free things come
    /// first, then the few that found no colour, then those with something firm, which so
    /// has the last word.
    static constexpr std::uint32_t kColours = 64;
    static constexpr std::uint32_t kNoColour = kColours;
    static constexpr std::uint32_t kFirmColours = kColours + 1;
    static constexpr std::uint32_t kAllColours = kFirmColours + kColours;

    struct Member {
        std::uint32_t motion = 0;
        std::uint64_t loose_colours = 0;
        std::uint64_t firm_colours = 0;
    };

    void gather(const SolverJob& job, std::size_t first_group, std::size_t last_group);
    [[nodiscard]] std::uint32_t member_for(const SolverJob& job, std::uint32_t motion);
    [[nodiscard]] std::uint32_t colour_for(const Touch& touch);
    void fill_batches(const SolverJob& job);
    void run_parts(const SolverJob& job);
    void put_back(const SolverJob& job);

    std::vector<Member> members_;
    std::vector<BodyMotion> motions_;
    std::vector<BodyMass> masses_;
    std::vector<Touch> touches_;
    std::vector<std::uint32_t> colours_;
    /// Places among the touches, colour by colour.
    std::vector<std::uint32_t> order_;
    /// The touch of each lane of each batch, or kNobody.
    std::vector<std::uint32_t> lanes_;
    std::vector<ContactBatch> batches_;
    /// Where a motion is among the members here.
    std::vector<std::uint32_t> places_;
};

}  // namespace vw::physics
