#include <VWPhysics/Solver/GroupSolver.hpp>

#include <algorithm>

namespace vw::physics {
namespace {

/// Fewer batches or members than these are done faster than shared.
constexpr std::size_t kFewestBatches = 4;
constexpr std::size_t kFewestMembers = 64;

}  // namespace

void GroupJob::work(Seat seat) const { solver.solve(*this, seat); }

void GroupSolver::solve(const GroupJob& job, Seat& seat) {
    seat.by_one([this, &job] { make_room(job); });
    take_motions(job, seat);
    fill_batches(job, seat);
    run_parts(job, seat);
    put_back(job, seat);
}

void GroupSolver::make_room(const GroupJob& job) {
    motions_.resize(job.members.size());
    masses_.resize(job.members.size());
    runs_.clear();
    std::size_t count = 0;
    for (const auto& phase : job.phases) {
        const std::size_t touches = phase.last_touch - phase.first_touch;
        const auto batches = phase.is_in_turn ? touches : (touches + kLanes - 1) / kLanes;
        runs_.push_back({{count, count + batches}, phase.first_touch,
                         phase.last_touch, phase.is_in_turn});
        count += batches;
    }
    batches_.resize(count);
    if (!motions_.empty()) {
        motions_[0] = {};
        masses_[0] = {};
    }
}

template <typename Use>
void GroupSolver::each_member(Seat& seat, Use&& use) {
    const Share all{1, std::max<std::size_t>(motions_.size(), 1)};
    seat.share(all, kFewestMembers, [&use](const Share& some) {
        for (auto i = some.first; i < some.last; ++i) {
            use(i);
        }
    });
}

template <typename Use>
void GroupSolver::each_batch(Seat& seat, Use&& use) {
    for (const auto& run : runs_) {
        const auto fewest = run.is_in_turn ? run.batches.size() : kFewestBatches;
        seat.share(run.batches, fewest, [this, &use](const Share& some) {
            for (auto i = some.first; i < some.last; ++i) {
                use(batches_[i]);
            }
        });
    }
}

template <typename Use>
void GroupSolver::each_touch(const GroupJob& job, Seat& seat, Use&& use) {
    seat.share({0, batches_.size()}, kFewestBatches, [&](const Share& some) {
        for (const auto& run : runs_) {
            const auto lanes = run.is_in_turn ? 1 : kLanes;
            const auto last_batch = std::min(some.last, run.batches.last);
            for (auto i = std::max(some.first, run.batches.first); i < last_batch; ++i) {
                const auto first = run.first_touch + (i - run.batches.first) * lanes;
                const auto last = std::min<std::size_t>(first + lanes, run.last_touch);
                for (auto k = first; k < last; ++k) {
                    use(batches_[i], k - first, job.touches[k]);
                }
            }
        }
    });
}

void GroupSolver::take_motions(const GroupJob& job, Seat& seat) {
    each_member(seat, [this, &job](std::size_t i) {
        motions_[i] = job.motions[job.members[i]];
        masses_[i] = job.masses[job.members[i]];
    });
}

void GroupSolver::fill_batches(const GroupJob& job, Seat& seat) {
    each_touch(job, seat, [this, &job](ContactBatch& batch, std::size_t lane, const Touch& touch) {
        if (lane == 0) {
            batch.clear();
        }
        batch.put(lane, touch, job.manifold_of(touch), motions_.data(), masses_.data());
    });
}

void GroupSolver::run_parts(const GroupJob& job, Seat& seat) {
    constexpr float kFastestSpring = 30.0F;
    constexpr float kDamping = 10.0F;
    const auto seconds = job.seconds / static_cast<float>(job.parts);
    const auto per_second = 1.0F / seconds;
    const auto hertz = 0.25F * per_second < kFastestSpring ? 0.25F * per_second : kFastestSpring;
    const auto loose = Softness::of(seconds, hertz, kDamping);
    const auto firm = Softness::of(seconds, 2.0F * hertz, kDamping);
    const Softness relaxed{};
    auto* motions = motions_.data();

    for (int part = 0; part < job.parts; ++part) {
        each_member(seat, [this, seconds](std::size_t i) {
            motions_[i].speed += masses_[i].speed_gain * seconds;
            motions_[i].spin += masses_[i].spin_gain * seconds;
        });
        each_batch(seat, [&](const ContactBatch& batch) { batch.start(motions); });
        each_batch(seat, [&](ContactBatch& batch) {
            batch.solve(motions, per_second, loose, firm);
        });
        each_member(seat, [this, seconds](std::size_t i) {
            motions_[i].moved += motions_[i].speed * seconds;
            motions_[i].turned += motions_[i].spin * seconds;
        });
        each_batch(seat, [&](ContactBatch& batch) {
            batch.solve(motions, per_second, relaxed, relaxed);
        });
    }
    each_batch(seat, [&](ContactBatch& batch) { batch.bounce(motions, job.bounce_speed); });
}

void GroupSolver::put_back(const GroupJob& job, Seat& seat) {
    each_touch(job, seat, [&job](const ContactBatch& batch, std::size_t lane, const Touch& touch) {
        batch.take(lane, job.manifold_of(touch));
    });
    each_member(seat, [this, &job](std::size_t i) {
        if (masses_[i].is_free > 0.0F) {
            job.motions[job.members[i]] = motions_[i].without_minus_zero();
        }
    });
}

}  // namespace vw::physics
