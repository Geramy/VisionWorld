#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace vw::storage {

/// Where the database is and how to get in, as libpq reads it, such as
/// "host=/run/postgresql dbname=vision_world". It may hold a password, so it is never
/// shown or logged.
class DatabaseAddress {
public:
    /// From the file that VW_DATABASE_FILE names, or else from VW_DATABASE. Empty when
    /// neither is set: then there is no database. Throws std::runtime_error for one
    /// that cannot be used.
    [[nodiscard]] static std::optional<DatabaseAddress> from_environment();

    /// Refuses a file that others can read.
    [[nodiscard]] static DatabaseAddress from_file(const std::filesystem::path& file);

    /// Refuses what libpq cannot read, without saying what it was.
    explicit DatabaseAddress(std::string text);

    [[nodiscard]] const std::string& secret_text() const { return text_; }

private:
    std::string text_;
};

}  // namespace vw::storage
