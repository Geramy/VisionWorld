#pragma once

#include <VWShared/Core/Bytes.hpp>

#include <libpq-fe.h>

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

namespace vw::storage {

/// What a statement returned, in PostgreSQL's binary format.
class Rows {
public:
    explicit Rows(PGresult* result) : result_(result) {}

    [[nodiscard]] int size() const { return PQntuples(result_.get()); }
    /// How many rows the statement inserted, updated or deleted.
    [[nodiscard]] std::int64_t changed() const;

    [[nodiscard]] bool is_null(int row, int column) const {
        return PQgetisnull(result_.get(), row, column) != 0;
    }

    /// For smallint, integer and bigint.
    [[nodiscard]] std::int64_t integer(int row, int column) const;
    [[nodiscard]] bool boolean(int row, int column) const { return integer(row, column) != 0; }
    /// For real.
    [[nodiscard]] float real(int row, int column) const;
    [[nodiscard]] std::string text(int row, int column) const;
    /// For bytea. It holds as long as these rows do.
    [[nodiscard]] ByteView bytes(int row, int column) const;

    /// For bytea that holds a public key.
    [[nodiscard]] std::array<std::uint8_t, 32> key(int row, int column) const;

    /// An id, kept as the signed number with the same bits.
    template <typename Id>
    [[nodiscard]] Id id(int row, int column) const {
        return static_cast<Id>(static_cast<std::uint64_t>(integer(row, column)));
    }

    template <typename Id>
    [[nodiscard]] std::optional<Id> optional_id(int row, int column) const {
        return is_null(row, column) ? std::nullopt : std::optional{id<Id>(row, column)};
    }

private:
    struct Clear {
        void operator()(PGresult* result) const { PQclear(result); }
    };

    std::unique_ptr<PGresult, Clear> result_;
};

}  // namespace vw::storage
