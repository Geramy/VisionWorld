#pragma once

#include <VWLand/Core/KeyHash.hpp>

#include <cstdint>
#include <optional>
#include <unordered_map>

namespace vw::storage {

/// Which version of each row this server saw last. New versions count once the
/// transaction that made them was kept.
template <typename Key>
class VersionTable {
public:
    /// With the plans. Empty for a row that is new to this server.
    [[nodiscard]] std::optional<std::int64_t> of(const Key& key) const {
        if (const auto plan = planned_.find(key); plan != planned_.end()) {
            return plan->second;
        }
        const auto found = known_.find(key);
        return found == known_.end() ? std::nullopt : std::optional{found->second};
    }

    void know(const Key& key, std::int64_t version) { known_.insert_or_assign(key, version); }

    /// `nullopt` for a row that is deleted.
    void plan(const Key& key, std::optional<std::int64_t> version) {
        planned_.insert_or_assign(key, version);
    }

    void forget_plans() { planned_.clear(); }

    void carry_out_plans() {
        for (const auto& [key, version] : planned_) {
            if (version) {
                known_.insert_or_assign(key, *version);
            } else {
                known_.erase(key);
            }
        }
        planned_.clear();
    }

private:
    std::unordered_map<Key, std::int64_t, land::KeyHash> known_;
    std::unordered_map<Key, std::optional<std::int64_t>, land::KeyHash> planned_;
};

}  // namespace vw::storage
