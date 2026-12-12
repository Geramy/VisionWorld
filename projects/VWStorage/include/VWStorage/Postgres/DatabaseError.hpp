#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>

namespace vw::storage {

/// Something went wrong between us and the database.
class DatabaseError : public std::runtime_error {
public:
    enum class Kind : std::uint8_t {
        /// Nobody answers, or the database is short of something. It may work later.
        TryAgain,
        /// Someone else changed the same thing first.
        Overtaken,
        /// The database will never do this.
        Refused,
    };

    DatabaseError(Kind kind, const std::string& message)
        : std::runtime_error(message), kind_(kind) {}

    /// The kind for an SQLSTATE, the code that PostgreSQL gives with every error.
    [[nodiscard]] static Kind kind_of(std::string_view state);

    [[nodiscard]] Kind kind() const { return kind_; }

private:
    Kind kind_;
};

}  // namespace vw::storage
