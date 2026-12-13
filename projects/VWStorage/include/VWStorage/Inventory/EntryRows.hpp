#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Inventory/Entry.hpp>
#include <VWStorage/Postgres/Connection.hpp>

#include <vector>

namespace vw::storage {

/// Reads and writes the entries of an inventory, many in one statement.
class EntryRows {
public:
    explicit EntryRows(Connection& connection) : connection_(connection) {}

    [[nodiscard]] std::vector<inventory::Entry> load(PersonId owner);
    void put(PersonId owner, const std::vector<inventory::Entry>& entries);
    void remove(PersonId owner, const std::vector<inventory::EntryId>& gone);

private:
    Connection& connection_;
};

}  // namespace vw::storage
