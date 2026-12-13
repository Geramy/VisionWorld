#include <VWInventory/Tree/EntryTree.hpp>

#include <VWShared/Inventory/HomeFolders.hpp>

#include <algorithm>

namespace vw::inventory {

bool EntryTree::is_folder(EntryId id) const {
    const auto* entry = find(id);
    return entry == nullptr ? id == kTop || HomeFolders::find(id) != nullptr : entry->is_folder();
}

const std::set<EntryId>& EntryTree::children_of(EntryId folder) const {
    static const std::set<EntryId> kNothing;
    const auto found = children_.find(folder);
    return found == children_.end() ? kNothing : found->second;
}

std::optional<EntryId> EntryTree::folder_of(EntryId id) const {
    if (const auto* entry = find(id)) {
        return entry->folder;
    }
    return HomeFolders::find(id) == nullptr ? std::nullopt : std::optional{kTop};
}

std::vector<EntryId> EntryTree::path_to(EntryId id) const {
    std::vector<EntryId> path;
    for (auto folder = folder_of(id); folder; folder = folder_of(id)) {
        path.push_back(id);
        id = *folder;
    }
    std::ranges::reverse(path);
    return path;
}

bool EntryTree::is_within(EntryId id, EntryId folder) const {
    const auto path = path_to(id);
    return folder == kTop || std::ranges::find(path, folder) != path.end();
}

bool EntryTree::is_in_trash(EntryId id) const {
    return id != HomeFolders::kTrash && is_within(id, HomeFolders::kTrash);
}

std::vector<EntryId> EntryTree::all_within(EntryId id) const {
    std::vector<EntryId> all{id};
    for (std::size_t i = 0; i < all.size(); ++i) {
        const auto& children = children_of(all[i]);
        all.insert(all.end(), children.begin(), children.end());
    }
    return all;
}

std::size_t EntryTree::height_of(EntryId id) const {
    if (!is_folder(id)) {
        return 0;
    }
    std::size_t highest = 0;
    for (const auto child : children_of(id)) {
        highest = std::max(highest, height_of(child));
    }
    return highest + 1;
}

std::string EntryTree::name_of(EntryId id) const {
    if (const auto* entry = find(id)) {
        return entry->name;
    }
    const auto* home = HomeFolders::find(id);
    return home == nullptr ? std::string{} : std::string{home->name};
}

void EntryTree::apply(const land::Changes<Entry>& changes) {
    for (const auto id : changes.gone) {
        forget(id);
    }
    for (const auto& entry : changes.put) {
        forget(entry.id);
        children_[entry.folder].insert(entry.id);
        entries_.put(entry);
    }
}

void EntryTree::forget(EntryId id) {
    const auto* entry = find(id);
    if (entry == nullptr) {
        return;
    }
    const auto siblings = children_.find(entry->folder);
    if (siblings->second.erase(id) > 0 && siblings->second.empty()) {
        children_.erase(siblings);
    }
    entries_.remove(id);
}

}  // namespace vw::inventory
