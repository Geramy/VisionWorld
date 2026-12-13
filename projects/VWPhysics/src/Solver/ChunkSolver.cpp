#include <VWPhysics/Solver/ChunkSolver.hpp>

#include <array>
#include <bit>

namespace vw::physics {
namespace {

constexpr std::uint32_t kNobody = 0xFFFF'FFFF;

}  // namespace

void ChunkSolver::solve(const SolverJob& job, std::size_t first_group, std::size_t last_group) {
    gather(job, first_group, last_group);
    fill_batches(job);
    run_parts(job);
    put_back(job);
}

std::uint32_t ChunkSolver::member_for(const SolverJob& job, std::uint32_t motion) {
    if (motion == 0) {
        return 0;
    }
    auto& place = places_[motion];
    if (place == 0) {
        place = static_cast<std::uint32_t>(members_.size());
        members_.push_back({motion, 0, 0});
        motions_.push_back(job.motions[motion]);
        masses_.push_back(job.masses[motion]);
    }
    return place;
}

/// The lowest colour that neither of the two has yet. It depends only on the touches of the
/// same group before this one.
std::uint32_t ChunkSolver::colour_for(const Touch& touch) {
    auto& a = members_[touch.a];
    auto& b = members_[touch.b];
    if (touch.is_a_free && touch.is_b_free) {
        const auto open = ~(a.loose_colours | b.loose_colours);
        if (open == 0) {
            return kNoColour;
        }
        const auto colour = static_cast<std::uint32_t>(std::countr_zero(open));
        a.loose_colours |= std::uint64_t{1} << colour;
        b.loose_colours |= std::uint64_t{1} << colour;
        return colour;
    }
    auto& only = touch.is_a_free ? a : b;
    const auto open = ~only.firm_colours;
    if (open == 0) {
        return kNoColour;
    }
    const auto colour = static_cast<std::uint32_t>(std::countr_zero(open));
    only.firm_colours |= std::uint64_t{1} << colour;
    return kFirmColours + colour;
}

void ChunkSolver::gather(const SolverJob& job, std::size_t first_group, std::size_t last_group) {
    members_.assign(1, {});
    motions_.assign(1, {});
    masses_.assign(1, {});
    touches_.clear();
    colours_.clear();
    if (places_.size() < job.motions.size()) {
        places_.resize(job.motions.size());
    }
    const auto first = job.groups[first_group].first_touch;
    const auto last = job.groups[last_group - 1].last_touch;
    for (auto i = first; i < last; ++i) {
        auto touch = job.touches[i];
        touch.a = member_for(job, touch.a);
        touch.b = member_for(job, touch.b);
        touches_.push_back(touch);
        colours_.push_back(colour_for(touch));
    }

    std::array<std::uint32_t, kAllColours + 1> starts{};
    for (const auto colour : colours_) {
        ++starts[colour + 1];
    }
    for (std::uint32_t colour = 0; colour < kAllColours; ++colour) {
        starts[colour + 1] += starts[colour];
    }
    order_.resize(touches_.size());
    for (std::uint32_t i = 0; i < touches_.size(); ++i) {
        order_[starts[colours_[i]]++] = i;
    }
}

void ChunkSolver::fill_batches(const SolverJob& job) {
    lanes_.clear();
    std::uint32_t colour = kNobody;
    for (const auto i : order_) {
        const bool is_same = colours_[i] == colour && colour != kNoColour;
        if (!is_same) {
            while (lanes_.size() % kLanes != 0) {
                lanes_.push_back(kNobody);
            }
            colour = colours_[i];
        }
        lanes_.push_back(i);
    }
    while (lanes_.size() % kLanes != 0) {
        lanes_.push_back(kNobody);
    }
    batches_.resize(lanes_.size() / kLanes);
    for (std::size_t i = 0; i < batches_.size(); ++i) {
        auto& batch = batches_[i];
        batch.clear();
        for (std::size_t lane = 0; lane < kLanes; ++lane) {
            const auto touch = lanes_[i * kLanes + lane];
            if (touch != kNobody) {
                batch.put(lane, touches_[touch], job.manifold_of(touches_[touch]), motions_.data(),
                          masses_.data());
            }
        }
    }
}

void ChunkSolver::run_parts(const SolverJob& job) {
    constexpr float kFastestSpring = 30.0F;
    constexpr float kDamping = 10.0F;
    const auto seconds = job.seconds / static_cast<float>(job.parts);
    const auto per_second = 1.0F / seconds;
    const auto hertz = 0.25F * per_second < kFastestSpring ? 0.25F * per_second : kFastestSpring;
    const auto loose = Softness::of(seconds, hertz, kDamping);
    const auto firm = Softness::of(seconds, 2.0F * hertz, kDamping);
    const Softness relaxed{};

    for (int part = 0; part < job.parts; ++part) {
        for (std::size_t i = 1; i < motions_.size(); ++i) {
            motions_[i].speed += masses_[i].speed_gain * seconds;
            motions_[i].spin += masses_[i].spin_gain * seconds;
        }
        for (const auto& batch : batches_) {
            batch.start(motions_.data());
        }
        for (auto& batch : batches_) {
            batch.solve(motions_.data(), per_second, loose, firm);
        }
        for (std::size_t i = 1; i < motions_.size(); ++i) {
            motions_[i].moved += motions_[i].speed * seconds;
            motions_[i].turned += motions_[i].spin * seconds;
        }
        for (auto& batch : batches_) {
            batch.solve(motions_.data(), per_second, relaxed, relaxed);
        }
    }
    for (auto& batch : batches_) {
        batch.bounce(motions_.data(), job.bounce_speed);
    }
}

void ChunkSolver::put_back(const SolverJob& job) {
    for (std::size_t i = 0; i < lanes_.size(); ++i) {
        if (lanes_[i] != kNobody) {
            batches_[i / kLanes].take(i % kLanes, job.manifold_of(touches_[lanes_[i]]));
        }
    }
    for (std::size_t i = 1; i < members_.size(); ++i) {
        const auto motion = members_[i].motion;
        places_[motion] = 0;
        if (masses_[i].is_free > 0.0F) {
            job.motions[motion] = motions_[i];
        }
    }
}

}  // namespace vw::physics
