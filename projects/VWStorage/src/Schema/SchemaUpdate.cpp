#include <VWStorage/Schema/SchemaUpdate.hpp>

#include <VWStorage/Postgres/Transaction.hpp>

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <span>
#include <stdexcept>

namespace vw::storage {
namespace {

constexpr std::size_t kDigits = 4;

bool is_numbered(const std::string& name) {
    return name.size() > kDigits && name[kDigits] == '_' &&
           std::ranges::all_of(name.substr(0, kDigits), [](char c) { return c >= '0' && c <= '9'; });
}

std::string contents_of(const std::filesystem::path& file) {
    std::ifstream input{file, std::ios::binary};
    std::string text{std::istreambuf_iterator<char>{input}, {}};
    if (!input || text.empty()) {
        throw std::runtime_error("Cannot read " + file.string());
    }
    return text;
}

}  // namespace

std::vector<SchemaUpdate::File> SchemaUpdate::files_in(const std::filesystem::path& folder) {
    std::vector<File> files;
    for (const auto& entry : std::filesystem::directory_iterator{folder}) {
        const auto name = entry.path().filename().string();
        if (entry.path().extension() != ".sql") {
            continue;
        }
        if (!is_numbered(name)) {
            throw std::runtime_error("Name it like 0001_land.sql: " + name);
        }
        files.push_back({.version = std::strtoll(name.substr(0, kDigits).c_str(), nullptr, 10),
                         .name = name,
                         .sql = contents_of(entry.path())});
    }
    std::ranges::sort(files, {}, &File::version);
    for (std::size_t i = 0; i < files.size(); ++i) {
        if (files[i].version != static_cast<std::int64_t>(i + 1)) {
            throw std::runtime_error("A number is missing or used twice near " + files[i].name);
        }
    }
    if (files.empty()) {
        throw std::runtime_error("No .sql files in " + folder.string());
    }
    return files;
}

std::vector<std::string> SchemaUpdate::run(const std::filesystem::path& folder) {
    const auto files = files_in(folder);
    {
        Transaction transaction{connection_};
        // CREATE IF NOT EXISTS alone can fail when two of these run at once.
        connection_.run("SELECT pg_advisory_xact_lock(hashtext('vision-world schema'))");
        connection_.run(
            "CREATE TABLE IF NOT EXISTS schema_updates ("
            "version bigint PRIMARY KEY, name text NOT NULL, checksum text NOT NULL, "
            "applied_at timestamptz NOT NULL DEFAULT now())");
        transaction.commit();
    }
    std::vector<std::string> applied;
    for (const auto& file : files) {
        if (run(file)) {
            applied.push_back(file.name);
        }
    }
    return applied;
}

bool SchemaUpdate::run(const File& file) {
    const auto sum =
        connection_
            .run("SELECT encode(sha256($1), 'hex')",
                 Parameters{ByteView{std::as_bytes(std::span{file.sql})}})
            .text(0, 0);
    Transaction transaction{connection_};
    connection_.run("LOCK TABLE schema_updates IN SHARE ROW EXCLUSIVE MODE");
    const auto before = connection_.run("SELECT checksum FROM schema_updates WHERE version = $1",
                                        Parameters{file.version});
    if (before.size() == 1) {
        if (before.text(0, 0) != sum) {
            throw std::runtime_error(file.name +
                                     " was changed after it ran. Put it back and add a new file");
        }
        return false;
    }
    connection_.run_script(file.sql);
    connection_.run("INSERT INTO schema_updates (version, name, checksum) VALUES ($1, $2, $3)",
                    Parameters{file.version, file.name, sum});
    transaction.commit();
    return true;
}

std::int64_t SchemaUpdate::version() {
    const auto table = connection_.run("SELECT to_regclass('schema_updates') IS NOT NULL");
    return table.boolean(0, 0)
               ? connection_.run("SELECT coalesce(max(version), 0) FROM schema_updates").integer(0, 0)
               : 0;
}

}  // namespace vw::storage
