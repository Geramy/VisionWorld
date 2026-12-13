#pragma once

#include <VWInventory/Office/InventoryLedger.hpp>
#include <VWInventory/Office/InventoryNews.hpp>
#include <VWLand/People/People.hpp>
#include <VWServer/Inventory/InventoryVisitor.hpp>
#include <VWShared/Inventory/InventoryPage.hpp>
#include <VWShared/Inventory/ShownGift.hpp>

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace vw::server {

/// Works out what a headset has to hear next about what it looks at.
class InventoryPages {
public:
    static constexpr std::size_t kMostFound = 100;

    InventoryPages(const inventory::InventoryLedger& ledger, const land::People& people)
        : ledger_(ledger), people_(people) {}

    /// Empty when there is nothing new. Ask again after each page.
    [[nodiscard]] std::optional<inventory::InventoryPage> next(InventoryVisitor& visitor,
                                                               TimePoint now) const;

    /// Something in the inventory changed.
    void note(InventoryVisitor& visitor, const inventory::RequestSettled& settled) const;

    /// What waits for the owner, without what comes back to them by itself.
    [[nodiscard]] std::vector<inventory::ShownGift> gifts() const;

private:
    /// Searching takes longer than anything else here.
    static constexpr std::chrono::milliseconds kTimePerSearch{200};

    [[nodiscard]] inventory::InventoryPage found(InventoryVisitor& visitor,
                                                 const std::string& text) const;
    [[nodiscard]] std::optional<inventory::InventoryPage> in_folder(
        InventoryVisitor& visitor, inventory::OpenFolder& open) const;
    void add_changes(InventoryVisitor& visitor, inventory::EntryId folder,
                     inventory::InventoryPage& page) const;
    void add_unsent(InventoryVisitor& visitor, inventory::EntryId folder,
                    inventory::InventoryPage& page) const;
    [[nodiscard]] inventory::ShownEntry shown(const inventory::Entry& entry) const;
    /// Empty when nobody knows any more.
    [[nodiscard]] std::string name_of(PersonId person) const;

    const inventory::InventoryLedger& ledger_;
    const land::People& people_;
};

}  // namespace vw::server
