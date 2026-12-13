#include <VWPhysics/Broadphase/PairBook.hpp>

#include <algorithm>

namespace vw::physics {

void PairBook::sort(std::vector<Pair>& pairs) {
    std::ranges::sort(pairs, {}, &Pair::key);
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
