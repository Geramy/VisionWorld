#include <VWStorage/Mail/OrderShelf.hpp>

#include <VWStorage/Land/LandFormat.hpp>
#include <VWStorage/Postgres/Transaction.hpp>

namespace vw::storage {

bool OrderShelf::place(PersonId person, const std::optional<land::Term>& term) {
    Transaction all{connection_};
    connection_.run("DELETE FROM suspension_orders WHERE person = $1", Parameters{person});
    const auto is_known =
        connection_.run("INSERT INTO suspension_orders (person, is_suspended, until) "
                        "SELECT person, $2, $3 FROM people WHERE person = $1",
                        Parameters{person, term.has_value(),
                                   LandFormat::column_of(term.value_or(land::Term{}))})
            .changed() != 0;
    all.commit();
    return is_known;
}

std::vector<land::SuspensionOrder> OrderShelf::all() {
    const auto rows =
        connection_.run("SELECT id, person, is_suspended, until FROM suspension_orders ORDER BY id");
    std::vector<land::SuspensionOrder> orders;
    for (int row = 0; row < rows.size(); ++row) {
        land::SuspensionOrder order{
            .id = rows.integer(row, 0), .person = rows.id<PersonId>(row, 1), .term = {}};
        if (rows.boolean(row, 2)) {
            order.term = LandFormat::term_of(
                rows.is_null(row, 3) ? std::nullopt : std::optional{rows.integer(row, 3)});
        }
        orders.push_back(order);
    }
    return orders;
}

void OrderShelf::remove(std::int64_t id) {
    connection_.run("DELETE FROM suspension_orders WHERE id = $1", Parameters{id});
}

}  // namespace vw::storage
