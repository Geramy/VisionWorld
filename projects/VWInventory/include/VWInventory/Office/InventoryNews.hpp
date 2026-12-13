#pragma once

#include <VWInventory/Office/InventoryLedger.hpp>
#include <VWInventory/Office/StoreErrands.hpp>
#include <VWLand/Core/Outcome.hpp>

#include <optional>
#include <variant>
#include <vector>

namespace vw::inventory {

/// An inventory is there now, or is there again after another server changed it. Whoever
/// looks into it has to look again.
struct InventoryReady {
    PersonId owner{};
};

/// A request was carried out and is stored, or never will be.
struct RequestSettled {
    Ticket ticket{};
    PersonId owner{};
    land::Outcome<InventoryLedger::Change> outcome;
    /// The folders that something of it lay in before.
    std::vector<EntryId> left;
};

/// What becomes of all that was asked of an InventoryOffice.
using InventoryNews = std::variant<InventoryReady, RequestSettled, WasRead, FoundUnused>;

}  // namespace vw::inventory
