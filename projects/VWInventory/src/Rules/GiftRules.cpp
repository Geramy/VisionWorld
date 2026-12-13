#include <VWInventory/Rules/FreeNames.hpp>
#include <VWInventory/Rules/InventoryRules.hpp>
#include <VWLand/Core/KeyHash.hpp>
#include <VWShared/Inventory/HomeFolders.hpp>

#include <map>
#include <unordered_map>
#include <utility>

namespace vw::inventory {

using land::Refusal;

InventoryRules::Result InventoryRules::give(const Ids& ids, PersonId receiver) const {
    const auto roots = outermost(ids);
    if (!roots) {
        return roots.refusal();
    }
    if (receiver == PersonId{} || receiver == base_.owner) {
        return Refusal::NoSuchPerson;
    }
    Gift gift{.giver = base_.owner, .receiver = receiver};
    Ids all;
    std::unordered_map<EntryId, EntryId, land::KeyHash> new_ids;
    for (const auto root : *roots) {
        if (base_.tree.is_in_trash(root)) {
            return Refusal::InTrash;
        }
        for (const auto id : base_.tree.all_within(root)) {
            auto entry = *base_.tree.find(id);
            if (!entry.allowed.include(Right::GiveAway)) {
                return Refusal::RightNotHeld;
            }
            gift.is_moved = gift.is_moved || !entry.allowed.include(Right::Copy);
            all.push_back(id);
            if (all.size() > base_.limits.most_at_once) {
                return Refusal::TooMany;
            }
            entry.id = new_ids[id] = EntryId{all.size()};
            entry.folder = id == root ? kTop : new_ids.at(entry.folder);
            entry.thrown_from.reset();
            gift.entries.push_back(std::move(entry));
        }
    }
    InventoryEdits edits;
    if (gift.is_moved) {
        edits.entries.gone = std::move(all);
    }
    edits.given = std::move(gift);
    return edits;
}

InventoryRules::Result InventoryRules::take(const Gift& gift) const {
    if (base_.tree.size() + gift.entries.size() > base_.limits.most_entries) {
        return Refusal::TooMany;
    }
    InventoryEdits edits;
    std::unordered_map<EntryId, EntryId, land::KeyHash> new_ids;
    std::map<EntryId, FreeNames> names;
    for (auto entry : gift.entries) {
        const auto is_outermost = entry.folder == kTop;
        entry.id = new_ids[entry.id] = base_.ids.take<EntryId>();
        if (is_outermost) {
            entry.folder = HomeFolders::for_kind(entry.kind);
            entry.name = names.try_emplace(entry.folder, base_.tree, entry.folder)
                             .first->second.take(entry.name);
        } else {
            entry.folder = new_ids.at(entry.folder);
        }
        if (!gift.is_back && !entry.is_folder()) {
            entry.allowed = entry.next_owner = entry.allowed & entry.next_owner;
        }
        edits.entries.put.push_back(std::move(entry));
    }
    edits.taken = gift;
    return edits;
}

InventoryRules::Result InventoryRules::refuse(const Gift& gift) const {
    if (gift.is_back) {
        return Refusal::NoSuchEntry;
    }
    InventoryEdits edits;
    edits.refused = gift;
    return edits;
}

}  // namespace vw::inventory
