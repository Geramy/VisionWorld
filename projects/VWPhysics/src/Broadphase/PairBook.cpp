#include <VWPhysics/Broadphase/PairBook.hpp>

#include <algorithm>

namespace vw::physics {

void PairBook::sort(std::vector<Pair>& pairs) {
    std::ranges::sort(pairs, {}, &Pair::key);
}

void PairBook::remove(std::span<const std::uint32_t> places) {
    if (places.empty()) {
        return;
    }
    auto out = pairs_.begin() + places.front();
    for (std::size_t i = 0; i < places.size(); ++i) {
        const auto next = i + 1 < places.size() ? pairs_.begin() + places[i + 1] : pairs_.end();
        out = std::move(pairs_.begin() + places[i] + 1, next, out);
    }
    pairs_.erase(out, pairs_.end());
}

/// From the back, so that nothing needs to be copied twice.
void PairBook::merge(const std::vector<Pair>& sorted) {
    if (sorted.empty()) {
        return;
    }
    auto old = pairs_.size();
    auto added = sorted.size();
    pairs_.resize(old + added);
    auto out = pairs_.size();
    while (added > 0) {
        if (old > 0 && pairs_[old - 1].key > sorted[added - 1].key) {
            pairs_[--out] = pairs_[--old];
        } else {
            pairs_[--out] = sorted[--added];
        }
    }
}

}  // namespace vw::physics
