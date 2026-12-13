#pragma once

#include <VWPhysics/Core/Handles.hpp>

#include <algorithm>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace vw::physics {

/// Two things that are near each other.
struct Pair {
    /// The numbers of both things, the lower one first. All pairs are kept in this order, so
    /// that the order of the work is the same on every machine.
    std::uint64_t key = 0;
    /// Where the two things are kept. `a` is the one with the lower number.
    std::uint32_t a = 0;
    std::uint32_t b = 0;
    /// Its place among the manifolds.
    std::uint32_t manifold = 0;
    bool may_touch = true;
    /// They press against each other, or did and have not come apart since.
    bool is_touching = false;
    /// Its manifold is that of this step.
    bool is_done = false;

    [[nodiscard]] static constexpr std::uint64_t key_of(BodyId a, BodyId b) {
        const auto first = static_cast<std::uint64_t>(a);
        const auto second = static_cast<std::uint64_t>(b);
        return first < second ? (first << 32U) | second : (second << 32U) | first;
    }
};

/// Pairs in the order of their keys.
class PairBook {
public:
    [[nodiscard]] std::span<Pair> pairs() { return pairs_; }
    [[nodiscard]] std::span<const Pair> pairs() const { return pairs_; }
    [[nodiscard]] std::size_t size() const { return pairs_.size(); }

    [[nodiscard]] const Pair* find(std::uint64_t key) const {
        const auto place = std::ranges::lower_bound(pairs_, key, {}, &Pair::key);
        return place != pairs_.end() && place->key == key ? &*place : nullptr;
    }

    /// Adds pairs in any order, some of them twice or known already. `accept(pair)` is asked
    /// once for each that is really new and may fill it in; it stays out when that is false.
    template <typename Accept>
    void add(std::vector<Pair>& candidates, Accept&& accept) {
        sort(candidates);
        std::size_t known = 0;
        std::size_t kept = 0;
        std::uint64_t before = kNoKey;
        for (auto& candidate : candidates) {
            const auto key = candidate.key;
            if (key == before) {
                continue;
            }
            before = key;
            while (known < pairs_.size() && pairs_[known].key < key) {
                ++known;
            }
            const bool is_known = known < pairs_.size() && pairs_[known].key == key;
            if (!is_known && accept(candidate)) {
                candidates[kept++] = candidate;
            }
        }
        candidates.resize(kept);
        merge(candidates);
    }

    /// Takes out every pair for which `leaves(pair)` is true.
    template <typename Leaves>
    void remove_if(Leaves&& leaves) {
        std::size_t kept = 0;
        for (std::size_t i = 0; i < pairs_.size(); ++i) {
            if (!leaves(pairs_[i])) {
                if (kept != i) {
                    pairs_[kept] = pairs_[i];
                }
                ++kept;
            }
        }
        pairs_.resize(kept);
    }

    /// Takes out the pairs at these places, which are sorted.
    void remove(std::span<const std::uint32_t> places);
    void merge(const std::vector<Pair>& sorted);
    static void sort(std::vector<Pair>& pairs);

private:
    static constexpr std::uint64_t kNoKey = ~std::uint64_t{0};

    std::vector<Pair> pairs_;
};

}  // namespace vw::physics
