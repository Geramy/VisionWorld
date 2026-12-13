#pragma once

#include <VWInventory/Tree/EntryTree.hpp>

#include <cstddef>
#include <string_view>
#include <vector>

namespace vw::inventory {

/// Finds folders and items by a part of their name, wherever they lie but in the trash.
struct NameSearch {
    /// Capital or small letters do not matter. Names that begin with `text` come first, and
    /// then the newest. At most `most` of them, and nothing for an empty `text`.
    [[nodiscard]] static std::vector<EntryId> find(const EntryTree& tree, std::string_view text,
                                                   std::size_t most);
};

}  // namespace vw::inventory
