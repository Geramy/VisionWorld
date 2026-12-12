#pragma once

#include <VWStorage/Postgres/Connection.hpp>

namespace vw::storage {

/// Keeps all that is done while it lives, or nothing unless `commit` returned.
class Transaction {
public:
    explicit Transaction(Connection& connection, const char* begin = "BEGIN")
        : connection_(connection) {
        connection_.run(begin);
    }

    ~Transaction() {
        if (is_open_) {
            try {
                connection_.run("ROLLBACK");
            } catch (const DatabaseError&) {
                // Then the connection is gone, and the database undoes it by itself.
            }
        }
    }

    Transaction(const Transaction&) = delete;
    Transaction& operator=(const Transaction&) = delete;

    /// When this fails with `TryAgain`, the changes may have been kept all the same.
    void commit() {
        is_open_ = false;
        connection_.run("COMMIT");
    }

private:
    Connection& connection_;
    bool is_open_ = true;
};

}  // namespace vw::storage
