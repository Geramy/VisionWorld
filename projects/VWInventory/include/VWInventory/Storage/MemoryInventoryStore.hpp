#pragma once

#include <VWInventory/Storage/IInventoryStore.hpp>
#include <VWLand/Core/Shelf.hpp>

#include <cstddef>
#include <cstdint>
#include <map>

namespace vw::inventory {

/// Keeps inventories for as long as the program runs.
class MemoryInventoryStore : public IInventoryStore<MemoryInventoryStore> {
public:
    [[nodiscard]] std::size_t content_count() const { return contents_.size(); }

private:
    friend class IInventoryStore<MemoryInventoryStore>;

    struct Inventory {
        InventoryStamp stamp;
        std::uint64_t last_id = 0;
        land::Shelf<Entry> entries;
    };
    struct Content {
        ByteBuffer bytes;
        std::size_t users = 0;
    };

    [[nodiscard]] std::optional<StoredInventory> do_load(PersonId owner) const;
    [[nodiscard]] land::Saving do_save(const InventoryChange& change);
    [[nodiscard]] std::optional<ByteBuffer> do_read(const ContentHash& hash) const;

    void count_users(const Entry* entry, int more);

    std::map<PersonId, Inventory> inventories_;
    std::map<ContentHash, Content> contents_;
};

}  // namespace vw::inventory
