#pragma once

#include <VWInventory/Storage/IInventoryStore.hpp>
#include <VWLand/Core/Shelf.hpp>

#include <cstddef>
#include <cstdint>
#include <map>
#include <vector>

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
    [[nodiscard]] bool do_clear_after(PersonId gone);
    [[nodiscard]] std::optional<Models> do_unused_of(const Models& models) const;

    void count_users(const Entry* entry, int more);
    void put_gift(const Gift& gift);
    void remove_gift(GiftId id);
    /// False when the change names a gift that does not wait, or one person has too many.
    [[nodiscard]] bool allows(const InventoryChange& change) const;
    [[nodiscard]] std::vector<Gift> gifts_for(PersonId receiver) const;

    std::map<PersonId, Inventory> inventories_;
    std::map<ContentHash, Content> contents_;
    std::map<GiftId, Gift> gifts_;
};

}  // namespace vw::inventory
