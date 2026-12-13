#pragma once

#include <VWStorage/Postgres/Connection.hpp>

#include <functional>
#include <optional>
#include <string>
#include <utility>

namespace vw::storage {

/// A store's way to the database. It connects by itself when it must, and only to tables
/// that have the version this program was built for.
class StoreLink {
public:
    using Report = std::function<void(const std::string& problem)>;

    /// `report` hears of each new problem once, and an empty text when it is over.
    explicit StoreLink(DatabaseAddress address, Report report = {})
        : address_(std::move(address)), report_(std::move(report)) {}

    /// Throws DatabaseError when there is no way to use the tables now.
    [[nodiscard]] Connection& open();
    /// The next `open` makes a new connection.
    void drop() { connection_.reset(); }

    /// An empty text when all is well.
    void note(const std::string& problem);

private:
    DatabaseAddress address_;
    Report report_;
    std::string last_problem_;
    std::optional<Connection> connection_;
};

}  // namespace vw::storage
