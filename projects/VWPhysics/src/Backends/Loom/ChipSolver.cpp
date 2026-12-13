#include <VWPhysics/Backends/Loom/ChipSolver.hpp>

#include <algorithm>

namespace vw::physics {
namespace {

/// Units that one thread packs at a time.
constexpr std::size_t kPiece = 512;

}  // namespace

bool ChipSolver::fill(const SolverJob& job) {
    const auto touches = order_.touches();
    const auto members = order_.members();
    threads_.each(touches.size(), kPiece, [&](const Share& some) {
        for (auto i = some.first; i < some.last; ++i) {
            auto touch = touches[i];
            manifolds_[i] = job.manifold_of(touch);
            touch.manifold = static_cast<std::uint32_t>(i);
            touches_[i] = touch;
        }
    });
    threads_.each(members.size(), kPiece, [&](const Share& some) {
        for (auto i = some.first; i < some.last; ++i) {
            const bool never_moves = members[i] == 0;
            motions_[i] = never_moves ? BodyMotion{} : job.motions[members[i]];
            masses_[i] = never_moves ? BodyMass{} : job.masses[members[i]];
        }
    });
    const auto seconds = job.seconds / static_cast<float>(job.parts);
    const auto parts = static_cast<std::uint32_t>(job.parts);
    passes_[0] = SolverPass::pushing(seconds, job.bounce_speed, parts);
    passes_[1] = SolverPass::holding(seconds, job.bounce_speed, parts);

    ranges_[0] = {0, static_cast<std::uint32_t>(members.size()), {}};
    ranges_[1] = {0, static_cast<std::uint32_t>(touches.size()), {}};
    const auto phases = order_.phases();
    for (std::size_t i = 0; i < phases.size(); ++i) {
        ranges_[kPhases + i] = phases[i];
    }
    const auto islands = order_.islands();
    for (std::size_t i = 0; i < islands.size(); ++i) {
        islands_[i] = islands[i];
    }
    return true;
}

bool ChipSolver::write(const SolverJob& job) const {
    const auto touches = order_.touches();
    threads_.each(touches.size(), kPiece, [&](const Share& some) {
        for (auto i = some.first; i < some.last; ++i) {
            auto& manifold = job.manifold_of(touches[i]);
            const auto& left = left_[i];
            for (std::uint32_t k = 0; k < manifold.count; ++k) {
                manifold.points[k].pressed = left.pressed[k];
                manifold.points[k].strongest = left.strongest[k];
                manifold.points[k].apart = left.apart[k];
            }
            manifold.dragged = left.dragged;
            manifold.twisted = left.twisted;
        }
    });
    const auto members = order_.members();
    threads_.each(members.size(), kPiece, [&](const Share& some) {
        for (auto i = some.first; i < some.last; ++i) {
            if (members[i] != 0 && job.masses[members[i]].is_free > 0.0F) {
                job.motions[members[i]] = moved_[i];
            }
        }
    });
    return true;
}

}  // namespace vw::physics
