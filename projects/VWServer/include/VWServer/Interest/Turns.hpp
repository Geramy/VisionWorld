#pragma once

#include <VWServer/Interest/TurnQueue.hpp>
#include <VWShared/Core/Ids.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <unordered_set>
#include <utility>
#include <vector>

namespace vw::server {

/// Whose turn it is that one player hears of them. The others stand in a few queues, one for
/// each pace. Everybody who has had their turn goes to the end of one, so whoever has waited
/// longest is always in front, and finding the next looks at the fronts alone: it costs the
/// same however many others there are.
template <std::size_t kPaces>
class Turns {
public:
    /// What becomes of somebody whose turn it was.
    struct Next {
        enum class What : std::uint8_t {
            /// They wait for their next turn at `pace`. `counts` unless nothing was sent.
            Again,
            /// They have no news. They are asked again in the next tick and go before others then.
            Waits,
            /// They have left, and are only back after add().
            Gone,
        };
        What what = What::Again;
        std::size_t pace = 0;
        bool counts = true;
    };

    /// So many ticks pass between two turns, when there is room for all. Whoever has waited
    /// for `longest` goes first.
    explicit Turns(const std::array<float, kPaces>& ticks,
                   std::uint32_t longest = std::numeric_limits<std::uint32_t>::max())
        : ticks_(ticks), longest_(longest) {}

    /// Somebody who was not told of yet, and who goes before all others. Nothing happens when
    /// they are there already.
    void add(std::size_t slot, PlayerId player) {
        if (listed_.insert(player).second) {
            fresh_.push_back({player, static_cast<std::uint32_t>(slot), 0});
        }
    }

    /// Somebody who is suddenly elsewhere, so that their pace is wrong: it is their turn now.
    void hurry(PlayerId player) {
        for (auto& queue : queues_) {
            if (const auto entry = queue.take_out(player)) {
                fresh_.push_back(*entry);
            }
        }
    }

    /// Calls `take(entry)` for all whose turn it is, the most urgent first, until `most` of them
    /// counted. It says what becomes of them, see Next.
    template <typename Take>
    void go(std::uint32_t tick, std::size_t most, Take&& take) {
        for (std::size_t pace = 0; pace < kPaces; ++pace) {
            urgency_[pace] = urgency_of(pace, tick);
        }
        for (std::size_t count = 0; count < most;) {
            const auto from = next_pace();
            if (from == kNobody) {
                break;
            }
            auto entry = (from == kFresh ? fresh_ : queues_[from]).pop();
            const Next next = take(std::as_const(entry));
            if (next.what == Next::What::Again) {
                entry.last = tick;
                queues_[next.pace].push_back(entry);
                count += next.counts ? 1 : 0;
                // It may be the only one there.
                urgency_[next.pace] = urgency_of(next.pace, tick);
            } else if (next.what == Next::What::Waits) {
                waiting_.push_back({from, entry});
            } else {
                listed_.erase(entry.player);
            }
            if (from != kFresh) {
                urgency_[from] = urgency_of(from, tick);
            }
        }
        // As they stood.
        for (; !waiting_.empty(); waiting_.pop_back()) {
            const auto& [from, entry] = waiting_.back();
            (from == kFresh ? fresh_ : queues_[from]).push_front(entry);
        }
    }

private:
    static constexpr std::size_t kFresh = kPaces;
    static constexpr std::size_t kNobody = kPaces + 1;

    /// 1 when it is the turn of whoever is in front.
    [[nodiscard]] float urgency_of(std::size_t pace, std::uint32_t tick) const {
        constexpr auto kGoesFirst = 1'000.0F;
        const auto& queue = queues_[pace];
        if (queue.is_empty()) {
            return 0.0F;
        }
        const auto waited = tick - queue.front().last;
        const auto share = static_cast<float>(waited) / ticks_[pace];
        return waited >= longest_ ? share + kGoesFirst : share;
    }

    [[nodiscard]] std::size_t next_pace() const {
        if (!fresh_.is_empty()) {
            return kFresh;
        }
        auto next = kNobody;
        for (std::size_t pace = 0; pace < kPaces; ++pace) {
            if (urgency_[pace] >= 1.0F && (next == kNobody || urgency_[pace] > urgency_[next])) {
                next = pace;
            }
        }
        return next;
    }

    std::array<float, kPaces> ticks_;
    std::uint32_t longest_;
    std::array<TurnQueue, kPaces> queues_;
    TurnQueue fresh_;
    std::array<float, kPaces> urgency_{};
    /// Who is in one of the queues.
    std::unordered_set<PlayerId> listed_;
    std::vector<std::pair<std::size_t, TurnQueue::Entry>> waiting_;
};

}  // namespace vw::server
