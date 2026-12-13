#include <VWPhysics/Backends/Loom/IslandOrder.hpp>

#include <algorithm>

namespace vw::physics {

/// Measured on gfx1151 and gfx1201: fuller islands are slower, as each has only so many lanes.
std::uint32_t IslandOrder::touches_for_one(std::uint32_t all) {
    if (all < 4'096) {
        return 1'024;
    }
    return all < 100'000 ? 2'048 : 4'096;
}

void IslandOrder::sort(const SolverJob& job, const Share& share) {
    members_.clear();
    touches_.clear();
    phases_.clear();
    islands_.clear();
    const auto groups = job.groups.subspan(share.first, share.last - share.first);
    if (groups.empty()) {
        return;
    }
    const auto first = groups.front().first_touch;
    const auto last = groups.back().last_touch;
    fits_ = std::ranges::all_of(groups, [this](const Group& group) {
        return group.last_touch - group.first_touch <= largest_group_;
    });
    const auto most = fits_ ? touches_for_one(last - first) : last - first;
    auto begin = first;
    for (std::size_t i = 0; i < groups.size(); ++i) {
        const bool is_full =
            i + 1 == groups.size() || groups[i + 1].last_touch - begin > most;
        if (is_full) {
            add(job.touches.subspan(begin, groups[i].last_touch - begin), job.motions.size());
            begin = groups[i].last_touch;
        }
    }
    // The longest first, so that no workgroup is left running alone at the end.
    std::ranges::stable_sort(islands_, [this](const Island& a, const Island& b) {
        return phases_[a.first_phase].count * a.phases > phases_[b.first_phase].count * b.phases;
    });
}

void IslandOrder::add(std::span<const Touch> touches, std::size_t motions) {
    if (touches.empty()) {
        return;
    }
    order_.sort(touches, motions);
    const auto members = static_cast<std::uint32_t>(members_.size());
    const auto first = static_cast<std::uint32_t>(touches_.size());
    const auto first_phase = static_cast<std::uint32_t>(phases_.size());
    members_.insert(members_.end(), order_.members().begin(), order_.members().end());
    for (auto touch : order_.touches()) {
        touch.a += members;
        touch.b += members;
        touches_.push_back(touch);
    }
    for (const auto& phase : order_.phases()) {
        const auto step = phase.is_in_turn ? 1U : phase.last_touch - phase.first_touch;
        for (auto i = phase.first_touch; i < phase.last_touch; i += step) {
            phases_.push_back({first + i, step, {}});
        }
    }
    islands_.push_back({members, static_cast<std::uint32_t>(order_.members().size()), first_phase,
                        static_cast<std::uint32_t>(phases_.size()) - first_phase});
}

}  // namespace vw::physics
