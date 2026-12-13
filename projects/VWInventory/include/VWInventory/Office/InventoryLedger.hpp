#pragma once

#include <VWInventory/Office/StoreErrands.hpp>
#include <VWInventory/Rules/InventoryRules.hpp>
#include <VWInventory/Storage/InventoryChange.hpp>
#include <VWInventory/Storage/StoredInventory.hpp>
#include <VWInventory/Tree/EntryTree.hpp>

#include <cstddef>
#include <deque>
#include <memory>

namespace vw::inventory {

/// The inventory of one person as it will be when all that waits is stored.
class InventoryLedger {
public:
    using Change = std::shared_ptr<const InventoryChange>;

    struct Waiting {
        Ticket ticket{};
        Change change;
        /// Where each entry of the change lay before.
        std::vector<EntryId> left;
    };

    InventoryLedger(PersonId owner, const StoredInventory& stored);

    [[nodiscard]] PersonId owner() const { return owner_; }
    [[nodiscard]] const EntryTree& tree() const { return tree_; }
    [[nodiscard]] const InventoryStamp& stamp() const { return stamp_; }
    /// What waits for the owner's yes or no.
    [[nodiscard]] const std::vector<Gift>& gifts() const { return gifts_; }
    /// Null for one that does not wait, or not any more.
    [[nodiscard]] const Gift* gift(GiftId id) const;
    /// Grows with every change to gifts().
    [[nodiscard]] std::uint64_t gift_changes() const { return gift_changes_; }
    /// One that another person has just given.
    void receive(Gift gift);

    [[nodiscard]] std::size_t waiting() const { return waiting_.size(); }

    /// What the next request starts from.
    [[nodiscard]] InventoryRules::Base base(land::Time now, const InventoryLimits& limits) {
        return {.tree = tree_, .ids = ids_, .owner = owner_, .now = now, .limits = limits};
    }

    /// Does the edits, and returns what has to be stored for that. `mark` is a new random
    /// number. A gift gets its id from it.
    Change add(Ticket ticket, InventoryEdits edits, std::uint64_t mark);

    /// The change that has waited longest is stored now, or never will be.
    [[nodiscard]] Waiting take_oldest();

private:
    PersonId owner_;
    EntryTree tree_;
    InventoryStamp stamp_;
    land::IdSource ids_{0};
    std::deque<Waiting> waiting_;
    std::vector<Gift> gifts_;
    std::uint64_t gift_changes_ = 0;
};

}  // namespace vw::inventory
