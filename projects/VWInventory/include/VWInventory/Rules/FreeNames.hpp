#pragma once

#include <VWInventory/Tree/EntryTree.hpp>

#include <string>
#include <unordered_set>

namespace vw::inventory {

/// The names in one folder, to give copies one of their own. Nothing forbids two entries
/// with the same name, but people could not tell a copy from the original.
class FreeNames {
public:
    FreeNames(const EntryTree& tree, EntryId folder);

    /// `name`, or with the first number that is free, as in "Chair 2". It is taken from then on.
    [[nodiscard]] std::string take(const std::string& name);

private:
    std::unordered_set<std::string> taken_;
};

}  // namespace vw::inventory
