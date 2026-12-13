#pragma once

#include <VWInventory/Storage/IInventoryStore.hpp>
#include <VWStorage/Schema/StoreLink.hpp>

#include <optional>
#include <utility>
#include <vector>

namespace vw::storage {

/// Keeps inventories in PostgreSQL. Of two servers that change the same one only the first
/// succeeds. Belongs to one thread at a time.
class PostgresInventoryStore : public inventory::IInventoryStore<PostgresInventoryStore> {
public:
    explicit PostgresInventoryStore(DatabaseAddress address, StoreLink::Report report = {})
        : link_(std::move(address), std::move(report)) {}

private:
    friend class inventory::IInventoryStore<PostgresInventoryStore>;

    [[nodiscard]] std::optional<inventory::StoredInventory> do_load(PersonId owner);
    [[nodiscard]] land::Saving do_save(const inventory::InventoryChange& change);
    [[nodiscard]] std::optional<ByteBuffer> do_read(const inventory::ContentHash& hash);
    /// The rest went with the person.
    [[nodiscard]] bool do_clear_after(PersonId gone);
    [[nodiscard]] std::optional<Models> do_unused_of(const Models& models);

    [[nodiscard]] land::Saving write(const inventory::InventoryChange& change);
    /// False when the stored inventory is not the one that the change was built on.
    [[nodiscard]] bool take_over(const inventory::InventoryChange& change);
    /// False when a gift does not wait any more, or the receiver has too many.
    [[nodiscard]] bool move_gifts(const inventory::InventoryEdits& edits);
    void forget_unused(const std::vector<inventory::ContentHash>& hashes);
    /// Notes the problem, and says what it means for a change.
    land::Saving failed(const DatabaseError& error);

    StoreLink link_;
};

}  // namespace vw::storage
