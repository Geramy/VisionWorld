#pragma once

#include <VWStorage/Land/VersionTable.hpp>
#include <VWStorage/Postgres/Connection.hpp>

#include <optional>

namespace vw::storage {

/// Writes rows that another server may be writing too. Whoever comes second finds the
/// version gone and is told so with `Overtaken`.
class VersionedRows {
public:
    explicit VersionedRows(Connection& connection) : connection_(connection) {}

    /// Inserts a row that is new to this server, or else updates it. Both return the new
    /// version and take `values`; `update` also takes the version it expects, last.
    template <typename Key>
    void put(VersionTable<Key>& versions, const Key& key, const char* insert, const char* update,
             Parameters values) {
        const auto version = versions.of(key);
        if (version) {
            values.add(*version);
        }
        versions.plan(key, changed_one(version ? update : insert, values).integer(0, 0));
    }

    /// Marks a row as changed for what belongs to it. `update` takes the key and the
    /// version, and returns the new version.
    template <typename Key>
    void touch(VersionTable<Key>& versions, const Key& key, const char* update) {
        const auto rows = changed_one(update, Parameters{key, versions.of(key)});
        versions.plan(key, rows.integer(0, 0));
    }

    /// `remove` takes `values` and the version it expects, last.
    template <typename Key>
    void remove(VersionTable<Key>& versions, const Key& key, const char* remove,
                Parameters values) {
        if (const auto version = versions.of(key)) {
            values.add(*version);
            static_cast<void>(changed_one(remove, values));
            versions.plan(key, std::nullopt);
        }
    }

private:
    [[nodiscard]] Rows changed_one(const char* sql, const Parameters& parameters) {
        auto rows = connection_.run(sql, parameters);
        if (rows.changed() != 1) {
            throw DatabaseError{DatabaseError::Kind::Overtaken, "Another server was first"};
        }
        return rows;
    }

    Connection& connection_;
};

}  // namespace vw::storage
