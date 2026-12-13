#include <VWInventory/Rules/InventoryRules.hpp>

#include <VWInventory/Rules/ContentCheck.hpp>
#include <VWLand/Core/Name.hpp>
#include <VWShared/Inventory/HomeFolders.hpp>

#include <algorithm>
#include <set>

namespace vw::inventory {

using land::Refusal;

land::Outcome<InventoryRules::Ids> InventoryRules::outermost(const Ids& ids) const {
    if (ids.empty()) {
        return Refusal::NoSuchEntry;
    }
    if (ids.size() > base_.limits.most_at_once) {
        return Refusal::TooMany;
    }
    const std::set<EntryId> named{ids.begin(), ids.end()};
    Ids roots;
    for (const auto id : named) {
        if (base_.tree.find(id) == nullptr) {
            return id == kTop || HomeFolders::find(id) != nullptr ? Refusal::HomeFolder
                                                                  : Refusal::NoSuchEntry;
        }
        auto above = base_.tree.path_to(id);
        above.pop_back();
        if (std::ranges::none_of(above, [&](EntryId folder) { return named.contains(folder); })) {
            roots.push_back(id);
        }
    }
    return roots;
}

std::optional<Refusal> InventoryRules::refusal_of(EntryId folder, std::size_t levels) const {
    if (!base_.tree.is_folder(folder)) {
        return Refusal::NoSuchEntry;
    }
    if (base_.tree.is_within(folder, HomeFolders::kTrash)) {
        return Refusal::InTrash;
    }
    return base_.tree.path_to(folder).size() + levels > base_.limits.most_depth
               ? std::optional{Refusal::TooDeep}
               : std::nullopt;
}

InventoryRules::Result InventoryRules::put(EntryId folder, EntryKind kind,
                                           const std::string& name) const {
    if (!land::is_name(name)) {
        return Refusal::BadName;
    }
    if (const auto refusal = refusal_of(folder, kind == EntryKind::Folder ? 1 : 0)) {
        return *refusal;
    }
    if (base_.tree.size() >= base_.limits.most_entries) {
        return Refusal::TooMany;
    }
    InventoryEdits edits;
    edits.entries.put.push_back({.id = base_.ids.take<EntryId>(),
                                 .folder = folder,
                                 .kind = kind,
                                 .name = name,
                                 .made_at = base_.now,
                                 .changed_at = base_.now,
                                 .maker = base_.owner});
    return edits;
}

InventoryRules::Result InventoryRules::make_folder(EntryId folder, const std::string& name) const {
    return put(folder, EntryKind::Folder, name);
}

InventoryRules::Result InventoryRules::keep(EntryId folder, EntryKind kind,
                                            const std::string& name,
                                            const ByteBuffer& content) const {
    if (!ContentCheck::is_good(kind, content)) {
        return Refusal::BadContent;
    }
    auto edits = put(folder, kind, name);
    if (edits) {
        edits->contents.push_back(SmallContent::of(content));
        edits->entries.put.front().content = edits->contents.front().hash;
    }
    return edits;
}

InventoryRules::Result InventoryRules::write(EntryId item, const ByteBuffer& content) const {
    const auto* known = base_.tree.find(item);
    if (known == nullptr || known->is_folder()) {
        return Refusal::NoSuchEntry;
    }
    if (base_.tree.is_in_trash(item)) {
        return Refusal::InTrash;
    }
    if (!known->allowed.include(Right::Change)) {
        return Refusal::RightNotHeld;
    }
    if (!ContentCheck::is_good(known->kind, content)) {
        return Refusal::BadContent;
    }
    InventoryEdits edits;
    edits.contents.push_back(SmallContent::of(content));
    auto& changed = edits.entries.put.emplace_back(*known);
    changed.content = edits.contents.front().hash;
    changed.changed_at = base_.now;
    return edits;
}

InventoryRules::Result InventoryRules::rename(EntryId id, const std::string& name) const {
    if (const auto found = outermost({id}); !found) {
        return found.refusal();
    }
    if (!land::is_name(name)) {
        return Refusal::BadName;
    }
    InventoryEdits edits;
    edits.entries.put.emplace_back(*base_.tree.find(id)).name = name;
    return edits;
}

InventoryRules::Result InventoryRules::move(const Ids& ids, EntryId folder) const {
    if (folder == HomeFolders::kTrash) {
        return throw_away(ids);
    }
    const auto roots = outermost(ids);
    if (!roots) {
        return roots.refusal();
    }
    if (const auto refusal = refusal_of(folder, 0)) {
        return *refusal;
    }
    InventoryEdits edits;
    for (const auto id : *roots) {
        if (base_.tree.is_within(folder, id)) {
            return Refusal::IntoItself;
        }
        if (const auto refusal = refusal_of(folder, base_.tree.height_of(id))) {
            return *refusal;
        }
        auto& moved = edits.entries.put.emplace_back(*base_.tree.find(id));
        moved.folder = folder;
        moved.thrown_from.reset();
    }
    return edits;
}

InventoryRules::Result InventoryRules::let_next_owner(const Ids& ids, Rights rights) const {
    const auto roots = outermost(ids);
    if (!roots) {
        return roots.refusal();
    }
    InventoryEdits edits;
    for (const auto root : *roots) {
        const auto& named = *base_.tree.find(root);
        if (!named.is_folder() && !named.allowed.include(rights)) {
            return Refusal::RightNotHeld;
        }
        for (const auto id : base_.tree.all_within(root)) {
            auto entry = *base_.tree.find(id);
            entry.next_owner = rights & entry.allowed;
            if (!entry.is_folder()) {
                edits.entries.put.push_back(std::move(entry));
            }
        }
    }
    return edits;
}

}  // namespace vw::inventory
