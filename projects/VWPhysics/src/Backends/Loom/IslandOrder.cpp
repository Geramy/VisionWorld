#include <VWPhysics/Backends/Loom/IslandOrder.hpp>

#include <algorithm>
#include <atomic>

namespace vw::physics {

/// Measured on gfx1151 and gfx1201: fuller islands are slower, as each has only so many lanes.
std::uint32_t IslandOrder::touches_for_one(std::uint32_t all) {
    if (all < 4'096) {
        return 1'024;
    }
    return all < 100'000 ? 2'048 : 4'096;
}

void IslandOrder::sort(const SolverJob& job, const Share& share, const SpareThreads& threads) {
    cut(job.groups.subspan(share.first, share.last - share.first));
    const auto pieces = std::span{pieces_}.first(piece_count_);
    orders_.resize(std::max(orders_.size(), threads.count()));
    touches_.resize(pieces.empty() ? 0 : pieces.back().last_touch - pieces.front().first_touch);
    std::atomic<std::size_t> next{0};
    threads.each(std::min(threads.count(), pieces.size()), 1, [&](const Share& seats) {
        for (auto seat = seats.first; seat < seats.last; ++seat) {
            for (auto i = next.fetch_add(1); i < pieces.size(); i = next.fetch_add(1)) {
                sort(pieces[i], orders_[seat], job);
            }
        }
    });
    add_up();
    threads.each(pieces.size(), 1, [&](const Share& some) {
        for (auto i = some.first; i < some.last; ++i) {
            join(pieces[i]);
        }
    });
    // The longest first, so that no workgroup is left running alone at the end.
    std::ranges::stable_sort(islands_, [this](const Island& a, const Island& b) {
        return phases_[a.first_phase].count * a.phases > phases_[b.first_phase].count * b.phases;
    });
}

void IslandOrder::cut(std::span<const Group> groups) {
    piece_count_ = 0;
    fits_ = std::ranges::all_of(groups, [this](const Group& group) {
        return group.last_touch - group.first_touch <= largest_group_;
    });
    if (groups.empty()) {
        return;
    }
    const auto all = groups.back().last_touch - groups.front().first_touch;
    const auto most = fits_ ? touches_for_one(all) : all;
    auto begin = groups.front().first_touch;
    for (std::size_t i = 0; i < groups.size(); ++i) {
        const auto end = groups[i].last_touch;
        const bool is_full = i + 1 == groups.size() || groups[i + 1].last_touch - begin > most;
        if (is_full && end > begin) {
            if (piece_count_ == pieces_.size()) {
                pieces_.emplace_back();
            }
            pieces_[piece_count_].first_touch = begin;
            pieces_[piece_count_++].last_touch = end;
            begin = end;
        }
    }
}

void IslandOrder::sort(Piece& piece, TouchOrder& order, const SolverJob& job) {
    order.sort(job.touches.subspan(piece.first_touch, piece.last_touch - piece.first_touch),
               job.motions.size());
    const auto first = piece.first_touch - pieces_.front().first_touch;
    std::ranges::copy(order.touches(), touches_.begin() + first);
    piece.members.assign(order.members().begin(), order.members().end());
    piece.phases.clear();
    for (const auto& phase : order.phases()) {
        const auto step = phase.is_in_turn ? 1U : phase.last_touch - phase.first_touch;
        for (auto i = phase.first_touch; i < phase.last_touch; i += step) {
            piece.phases.push_back({first + i, step, {}});
        }
    }
}

/// Where the members and phases of each piece begin among all.
void IslandOrder::add_up() {
    islands_.clear();
    Island next;
    for (auto& piece : std::span{pieces_}.first(piece_count_)) {
        next.members = static_cast<std::uint32_t>(piece.members.size());
        next.phases = static_cast<std::uint32_t>(piece.phases.size());
        piece.island = next;
        islands_.push_back(next);
        next.first_member += next.members;
        next.first_phase += next.phases;
    }
    members_.resize(next.first_member);
    phases_.resize(next.first_phase);
}

void IslandOrder::join(const Piece& piece) {
    std::ranges::copy(piece.members, members_.begin() + piece.island.first_member);
    std::ranges::copy(piece.phases, phases_.begin() + piece.island.first_phase);
    const auto first = piece.first_touch - pieces_.front().first_touch;
    const auto count = piece.last_touch - piece.first_touch;
    for (auto& touch : std::span{touches_}.subspan(first, count)) {
        touch.a += piece.island.first_member;
        touch.b += piece.island.first_member;
    }
}

}  // namespace vw::physics
