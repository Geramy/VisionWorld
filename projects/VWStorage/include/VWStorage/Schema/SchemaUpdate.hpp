#pragma once

#include <VWStorage/Postgres/Connection.hpp>

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace vw::storage {

/// Brings the tables up to date with the files 0001_name.sql, 0002_name.sql and so on,
/// in that order. Each file runs once, whole or not at all, so this is safe to repeat.
/// Never change a file that ran anywhere: add the next one.
class SchemaUpdate {
public:
    /// What this program works with: the number of the last file.
    static constexpr std::int64_t kVersion = 15;

    explicit SchemaUpdate(Connection& connection) : connection_(connection) {}

    /// Returns the names of the files that were new. Throws std::runtime_error when the
    /// files are not complete, or one was changed after it ran.
    std::vector<std::string> run(const std::filesystem::path& folder);

    /// The number of the last file that ran, 0 for an empty database.
    [[nodiscard]] std::int64_t version();

private:
    struct File {
        std::int64_t version = 0;
        std::string name;
        std::string sql;
    };

    [[nodiscard]] static std::vector<File> files_in(const std::filesystem::path& folder);
    /// False when it ran before.
    bool run(const File& file);

    Connection& connection_;
};

}  // namespace vw::storage
