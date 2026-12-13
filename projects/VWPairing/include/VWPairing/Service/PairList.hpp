#pragma once

#include <VWPairing/Keeping/IPairStore.hpp>

#include <algorithm>
#include <utility>
#include <vector>

namespace vw::pairing {

/// The pairs of this device as they are kept, read only once.
template <typename Store>
class PairList {
public:
    explicit PairList(Store store) : store_(std::move(store)), pairs_(store_.all()) {}

    [[nodiscard]] const std::vector<Pair>& all() const { return pairs_; }
    [[nodiscard]] std::vector<PairKeys> keys() const {
        std::vector<PairKeys> keys;
        std::ranges::transform(pairs_, std::back_inserter(keys), &Pair::keys);
        return keys;
    }
    [[nodiscard]] std::vector<Bytes32> hints() const {
        std::vector<Bytes32> hints;
        std::ranges::transform(pairs_, std::back_inserter(hints), [](const auto& pair) { return pair.keys.hint; });
        return hints;
    }

    /// False when it could not be kept.
    [[nodiscard]] bool add(const Pair& pair) {
        if (!store_.keep(pair)) {
            return false;
        }
        pairs_.push_back(pair);
        return true;
    }
    void remove(const Bytes32& name) {
        store_.remove(name);
        std::erase_if(pairs_, [&](const auto& pair) { return pair.keys.name == name; });
    }

private:
    Store store_;
    std::vector<Pair> pairs_;
};

}  // namespace vw::pairing
