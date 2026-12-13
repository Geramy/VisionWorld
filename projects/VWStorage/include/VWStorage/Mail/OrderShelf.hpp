#pragma once

#include <VWLand/Mail/OperatorOrder.hpp>
#include <VWStorage/Postgres/Connection.hpp>

#include <cstdint>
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
    [[nodiscard]] bool place(const land::SuspendPerson& order);
    [[nodiscard]] bool place(const land::HideThings& order);
    /// False when no such thing stands anywhere.
    [[nodiscard]] bool place(const land::TakeThing& order);
    /// False when nobody imported it, or it was forgotten.
    [[nodiscard]] bool place(const land::TakeModel& order);

    /// Those about people who may not come in first, then the oldest first.
    [[nodiscard]] std::vector<land::OperatorOrder> all();
    void remove(const land::OperatorOrder& order);

private:
    Connection& connection_;
};

}  // namespace vw::storage
