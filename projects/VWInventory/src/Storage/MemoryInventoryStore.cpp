#include <VWInventory/Storage/MemoryInventoryStore.hpp>

namespace vw::inventory {

std::optional<StoredInventory> MemoryInventoryStore::do_load(PersonId owner) const {
    const auto found = inventories_.find(owner);
    if (found == inventories_.end()) {
        return StoredInventory{};
    }
    const auto& [stamp, last_id, entries] = found->second;
    return StoredInventory{
        .stamp = stamp, .last_id = last_id, .entries = entries.everything().put};
}

land::Saving MemoryInventoryStore::do_save(const InventoryChange& change) {
    auto& inventory = inventories_[change.owner];
    if (inventory.stamp == change.after) {
        return land::Saving::Saved;
    }
    if (inventory.stamp != change.before) {
        return land::Saving::Overtaken;
    }
    for (const auto& content : change.edits.contents) {
        contents_.try_emplace(content.hash, Content{.bytes = content.bytes});
    }
    const auto& entries = change.edits.entries;
    for (const auto& entry : entries.put) {
        count_users(&entry, 1);
        count_users(inventory.entries.find(entry.id), -1);
    }
    for (const auto id : entries.gone) {
        count_users(inventory.entries.find(id), -1);
    }
    inventory.entries.apply(entries);
    inventory.stamp = change.after;
    inventory.last_id = change.last_id;
    for (const auto& hash : change.released) {
        const auto found = contents_.find(hash);
        if (found != contents_.end() && found->second.users == 0) {
            contents_.erase(found);
        }
    }
    return land::Saving::Saved;
}

std::optional<ByteBuffer> MemoryInventoryStore::do_read(const ContentHash& hash) const {
    const auto found = contents_.find(hash);
    return found == contents_.end() ? ByteBuffer{} : found->second.bytes;
}

void MemoryInventoryStore::count_users(const Entry* entry, int more) {
    if (entry != nullptr && entry->content) {
        contents_[*entry->content].users += static_cast<std::size_t>(more);
    }
}

}  // namespace vw::inventory
