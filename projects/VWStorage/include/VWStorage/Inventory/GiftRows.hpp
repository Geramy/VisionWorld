#pragma once

#include <VWInventory/Gifts/Gift.hpp>
#include <VWStorage/Postgres/Connection.hpp>

#include <vector>

namespace vw::storage {

/// Reads and writes the gifts that wait for an answer.
class GiftRows {
public:
    explicit GiftRows(Connection& connection) : connection_(connection) {}

    [[nodiscard]] std::vector<inventory::Gift> load_for(PersonId receiver);
    /// False when too many wait for the receiver already.
    [[nodiscard]] bool add(const inventory::Gift& gift);
    /// Both are false when the gift does not wait for this person any more.
    [[nodiscard]] bool remove(const inventory::Gift& gift);
    [[nodiscard]] bool send_back(const inventory::Gift& gift);

private:
    Connection& connection_;
};

}  // namespace vw::storage
