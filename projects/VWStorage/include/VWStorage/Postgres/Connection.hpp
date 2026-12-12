#pragma once

#include <VWStorage/Postgres/DatabaseAddress.hpp>
#include <VWStorage/Postgres/DatabaseError.hpp>
#include <VWStorage/Postgres/Parameters.hpp>
#include <VWStorage/Postgres/Rows.hpp>

#include <chrono>
#include <memory>
#include <string>

namespace vw::storage {

/// One connection to PostgreSQL, for one thread. Everything throws DatabaseError when
/// it fails. After a `TryAgain` the connection may be broken: make a new one.
class Connection {
public:
    /// A database that says nothing for this long counts as gone, also when the
    /// connection looks fine, as with a frozen machine.
    static constexpr std::chrono::seconds kPatience{10};

    explicit Connection(const DatabaseAddress& address);

    /// Runs one statement. `sql` is always written in the source, and everything else
    /// goes into `parameters`.
    Rows run(const char* sql, const Parameters& parameters = {});

    /// Runs a file of statements, which may take long.
    void run_script(const std::string& sql);

private:
    struct Close {
        void operator()(PGconn* connection) const { PQfinish(connection); }
    };

    void wait_for_answer(std::chrono::seconds patience);
    [[nodiscard]] Rows take_answer(std::chrono::seconds patience);
    [[noreturn]] void fail(const std::string& what);

    std::unique_ptr<PGconn, Close> connection_;
};

}  // namespace vw::storage
