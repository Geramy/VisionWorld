#include <VWStorage/Mail/OrderShelf.hpp>

#include <VWStorage/Land/LandFormat.hpp>
#include <VWStorage/Postgres/Transaction.hpp>

#include <optional>
#include <variant>

namespace vw::storage {

bool OrderShelf::place(const land::SuspendPerson& order) {
    Transaction all{connection_};
    connection_.run("DELETE FROM suspension_orders WHERE person = $1", Parameters{order.person});
    const auto is_known =
        connection_.run("INSERT INTO suspension_orders (person, is_suspended, until) "
                        "SELECT person, $2, $3 FROM people WHERE person = $1",
                        Parameters{order.person, order.term.has_value(),
                                   LandFormat::column_of(order.term.value_or(land::Term{}))})
            .changed() != 0;
    all.commit();
    return is_known;
}

bool OrderShelf::place(const land::HideThings& order) {
    Transaction all{connection_};
    connection_.run("DELETE FROM thing_orders WHERE person = $1", Parameters{order.person});
    const auto is_known = connection_.run("INSERT INTO thing_orders (person, is_hidden) "
                                          "SELECT person, $2 FROM people WHERE person = $1",
                                          Parameters{order.person, order.is_hidden})
                              .changed() != 0;
    all.commit();
    return is_known;
}

bool OrderShelf::place(const land::TakeThing& order) {
    return connection_.run("INSERT INTO thing_orders (thing) "
                           "SELECT thing FROM things WHERE thing = $1",
                           Parameters{order.thing})
               .changed() != 0;
}

bool OrderShelf::place(const land::TakeModel& order) {
    return connection_.run("INSERT INTO thing_orders (model) "
                           "SELECT model FROM imported_models WHERE model = $1",
                           Parameters{order.file})
               .changed() != 0;
}

std::vector<land::OperatorOrder> OrderShelf::all() {
    const auto rows =
        connection_.run("SELECT id, person, is_suspended, until FROM suspension_orders ORDER BY id");
    std::vector<land::OperatorOrder> orders;
    for (int row = 0; row < rows.size(); ++row) {
        land::SuspendPerson order{.person = rows.id<PersonId>(row, 1), .term = {}};
        if (rows.boolean(row, 2)) {
            order.term = LandFormat::term_of(
                rows.is_null(row, 3) ? std::nullopt : std::optional{rows.integer(row, 3)});
        }
        orders.push_back({.id = rows.integer(row, 0), .what = order});
    }
    const auto about_things =
        connection_.run("SELECT id, person, is_hidden, thing, model FROM thing_orders ORDER BY id");
    for (int row = 0; row < about_things.size(); ++row) {
        land::OperatorOrder order{.id = about_things.integer(row, 0), .what = {}};
        if (!about_things.is_null(row, 4)) {
            order.what = land::TakeModel{about_things.key(row, 4)};
        } else if (about_things.is_null(row, 3)) {
            order.what = land::HideThings{.person = about_things.id<PersonId>(row, 1),
                                          .is_hidden = about_things.boolean(row, 2)};
        } else {
            order.what = land::TakeThing{about_things.id<ThingId>(row, 3)};
        }
        orders.push_back(order);
    }
    return orders;
}

void OrderShelf::remove(const land::OperatorOrder& order) {
    const auto is_about_things = !std::holds_alternative<land::SuspendPerson>(order.what);
    connection_.run(is_about_things ? "DELETE FROM thing_orders WHERE id = $1"
                                    : "DELETE FROM suspension_orders WHERE id = $1",
                    Parameters{order.id});
}

}  // namespace vw::storage
