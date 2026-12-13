#pragma once

#include <VWLand/Mail/SuspensionOrder.hpp>
#include <VWStorage/Postgres/Connection.hpp>

#include <cstdint>
#include <optional>
#include <vector>

namespace vw::storage {

/// Orders for the running server in the database. Everything throws DatabaseError when it
/// fails.
class OrderShelf {
public:
    /// `connection` must outlive this.
    explicit OrderShelf(Connection& connection) : connection_(connection) {}

    /// Takes the place of earlier orders about the person. False when there is nobody with
    /// this number.
    [[nodiscard]] bool place(PersonId person, const std::optional<land::Term>& term);

    /// Oldest first.
    [[nodiscard]] std::vector<land::SuspensionOrder> all();
    void remove(std::int64_t id);

private:
    Connection& connection_;
};

}  // namespace vw::storage
