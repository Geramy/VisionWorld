#include <VWInventory/Rules/InventoryRules.hpp>

#include <VWShared/Inventory/HomeFolders.hpp>

#include <iterator>

namespace vw::inventory {

using land::Refusal;

InventoryRules::Result InventoryRules::throw_away(const Ids& ids) const {
    const auto roots = outermost(ids);
    if (!roots) {
        return roots.refusal();
    }
    InventoryEdits edits;
    for (const auto id : *roots) {
        if (base_.tree.is_in_trash(id)) {
            return Refusal::InTrash;
        }
        auto& thrown = edits.entries.put.emplace_back(*base_.tree.find(id));
        thrown.thrown_from = thrown.folder;
        thrown.folder = HomeFolders::kTrash;
    }
    return edits;
}

EntryId InventoryRules::way_back_of(const Entry& entry) const {
    const auto levels = base_.tree.height_of(entry.id);
    if (entry.thrown_from && !refusal_of(*entry.thrown_from, levels)) {
        return *entry.thrown_from;
    }
    const auto home = HomeFolders::for_kind(entry.kind);
    return refusal_of(home, levels) ? kTop : home;
}

InventoryRules::Result InventoryRules::restore(const Ids& ids) const {
    const auto roots = outermost(ids);
    if (!roots) {
        return roots.refusal();
    }
    InventoryEdits edits;
    for (const auto id : *roots) {
        if (!base_.tree.is_in_trash(id)) {
            return Refusal::NoSuchEntry;
        }
        auto& back = edits.entries.put.emplace_back(*base_.tree.find(id));
        back.folder = way_back_of(back);
        back.thrown_from.reset();
    }
    return edits;
}

InventoryRules::Result InventoryRules::remove(const Ids& ids) const {
    const auto roots = outermost(ids);
    if (!roots) {
        return roots.refusal();
    }
    for (const auto id : *roots) {
        if (!base_.tree.is_in_trash(id)) {
            return Refusal::NoSuchEntry;
        }
    }
    return gone_for_good(*roots);
}

InventoryRules::Result InventoryRules::empty_trash() const {
    const auto& thrown = base_.tree.children_of(HomeFolders::kTrash);
    return gone_for_good({thrown.begin(), thrown.end()});
}

InventoryRules::Result InventoryRules::gone_for_good(const Ids& roots) const {
    InventoryEdits edits;
    for (const auto root : roots) {
        const auto all = base_.tree.all_within(root);
        edits.entries.gone.insert(edits.entries.gone.end(), all.begin(), all.end());
    }
    return edits;
}

}  // namespace vw::inventory
