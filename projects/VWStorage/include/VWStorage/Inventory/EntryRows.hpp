#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Inventory/Entry.hpp>
#include <VWShared/Inventory/GiftId.hpp>
#include <VWStorage/Postgres/Connection.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace vw::storage {

/// Reads and writes the entries of one inventory or one gift, many in one statement.
class EntryRows {
public:
    EntryRows(Connection& connection, PersonId owner)
        : connection_(connection),
          table_("inventory_entries"),
          column_("person"),
          number_(static_cast<std::uint64_t>(owner)) {}
    EntryRows(Connection& connection, inventory::GiftId gift)
        : connection_(connection),
          table_("gift_entries"),
          column_("gift"),
          number_(static_cast<std::uint64_t>(gift)) {}

    [[nodiscard]] std::vector<inventory::Entry> load();
    void put(const std::vector<inventory::Entry>& entries);
    void remove(const std::vector<inventory::EntryId>& gone);

private:
    Connection& connection_;
    /// The table, and the column in it that says whose an entry is.
    std::string table_;
    std::string column_;
    std::uint64_t number_;
};

}  // namespace vw::storage
