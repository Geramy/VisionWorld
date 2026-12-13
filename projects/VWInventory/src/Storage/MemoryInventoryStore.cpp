#include <VWInventory/Storage/MemoryInventoryStore.hpp>

#include <VWShared/Packets/Objects/ModelWire.hpp>

#include <algorithm>
#include <iterator>

namespace vw::inventory {

std::optional<StoredInventory> MemoryInventoryStore::do_load(PersonId owner) const {
    const auto found = inventories_.find(owner);
    if (found == inventories_.end()) {
        return StoredInventory{.gifts = gifts_for(owner)};
    }
    const auto& [stamp, last_id, entries] = found->second;
    return StoredInventory{
        .stamp = stamp,
        .last_id = last_id,
        .entries = entries.everything().put,
        .gifts = gifts_for(owner)};
}

land::Saving MemoryInventoryStore::do_save(const InventoryChange& change) {
    auto& inventory = inventories_[change.owner];
    if (inventory.stamp == change.after) {
        return land::Saving::Saved;
    }
    if (inventory.stamp != change.before) {
        return land::Saving::Overtaken;
    }
    if (!allows(change)) {
        return land::Saving::Impossible;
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
    if (change.edits.given) {
        put_gift(*change.edits.given);
    }
    for (const auto* settled : {&change.edits.taken, &change.edits.refused}) {
        if (*settled) {
            remove_gift((*settled)->id);
        }
    }
    if (change.edits.refused && change.edits.refused->is_moved) {
        put_gift(sent_back(*change.edits.refused));
    }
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

bool MemoryInventoryStore::do_clear_after(PersonId gone) {
    const auto gifts = gifts_;
    for (const auto& [id, gift] : gifts) {
        if (gift.receiver == gone && gift.is_moved && gift.giver != gone) {
            gifts_.at(id) = sent_back(gift);
        } else if (gift.receiver == gone || gift.giver == gone) {
            remove_gift(id);
        }
    }
    const auto left = inventories_.extract(gone);
    if (!left.empty()) {
        for (const auto& entry : left.mapped().entries.everything().put) {
            count_users(&entry, -1);
        }
    }
    std::erase_if(contents_, [](const auto& content) { return content.second.users == 0; });
    return true;
}

std::optional<MemoryInventoryStore::Models> MemoryInventoryStore::do_unused_of(
    const Models& models) const {
    Models unused;
    std::ranges::copy_if(models, std::back_inserter(unused), [&](const auto& model) {
        return !contents_.contains(ContentHash::of(packets::ModelWire::bytes_of(model)));
    });
    return unused;
}

bool MemoryInventoryStore::allows(const InventoryChange& change) const {
    const auto& [entries, contents, given, taken, refused] = change.edits;
    for (const auto* settled : {&taken, &refused}) {
        const auto found = *settled ? gifts_.find((*settled)->id) : gifts_.end();
        if (*settled && (found == gifts_.end() || found->second.receiver != change.owner)) {
            return false;
        }
    }
    return !given || gifts_for(given->receiver).size() < kMostGifts;
}

std::vector<Gift> MemoryInventoryStore::gifts_for(PersonId receiver) const {
    std::vector<Gift> all;
    for (const auto& [id, gift] : gifts_) {
        if (gift.receiver == receiver) {
            all.push_back(gift);
        }
    }
    return all;
}

void MemoryInventoryStore::put_gift(const Gift& gift) {
    for (const auto& entry : gift.entries) {
        count_users(&entry, 1);
    }
    gifts_.insert_or_assign(gift.id, gift);
}

void MemoryInventoryStore::remove_gift(GiftId id) {
    for (const auto& entry : gifts_.at(id).entries) {
        count_users(&entry, -1);
    }
    gifts_.erase(id);
}

void MemoryInventoryStore::count_users(const Entry* entry, int more) {
    if (entry != nullptr && entry->content) {
        contents_[*entry->content].users += static_cast<std::size_t>(more);
    }
}

}  // namespace vw::inventory
