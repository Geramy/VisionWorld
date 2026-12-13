#include <VWInventory/Rules/FreeNames.hpp>
#include <VWInventory/Rules/InventoryRules.hpp>

#include <algorithm>
#include <unordered_map>

namespace vw::inventory {

using land::Refusal;

InventoryRules::Result InventoryRules::copy(const Ids& ids, EntryId folder) const {
    const auto roots = outermost(ids);
    if (!roots) {
        return roots.refusal();
    }
    if (const auto refusal = refusal_of(folder, 0)) {
        return *refusal;
    }
    FreeNames names{base_.tree, folder};
    InventoryEdits edits;
    for (const auto root : *roots) {
        if (base_.tree.is_within(folder, root)) {
            return Refusal::IntoItself;
        }
        if (const auto refusal = refusal_of(folder, base_.tree.height_of(root))) {
            return *refusal;
        }
        const auto originals = base_.tree.all_within(root);
        if (base_.tree.size() + edits.entries.put.size() + originals.size() >
            base_.limits.most_entries) {
            return Refusal::TooMany;
        }
        std::unordered_map<EntryId, EntryId, land::KeyHash> copies;
        for (const auto id : originals) {
            auto entry = *base_.tree.find(id);
            if (!entry.allowed.include(Right::Copy)) {
                return Refusal::RightNotHeld;
            }
            entry.id = copies[id] = base_.ids.take<EntryId>();
            entry.folder = id == root ? folder : copies.at(entry.folder);
            entry.thrown_from.reset();
            if (id == root) {
                entry.name = names.take(entry.name);
            }
            edits.entries.put.push_back(std::move(entry));
        }
    }
    return edits;
}

}  // namespace vw::inventory
