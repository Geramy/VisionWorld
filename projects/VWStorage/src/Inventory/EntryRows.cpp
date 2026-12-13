#include <VWStorage/Inventory/EntryRows.hpp>

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>

namespace vw::storage {
namespace {

using inventory::Entry;
using inventory::EntryId;
using inventory::Rights;

land::Time time_of(std::int64_t seconds) { return land::Time{std::chrono::seconds{seconds}}; }

Entry entry_of(const Rows& rows, int row) {
    Entry entry{.id = rows.id<EntryId>(row, 0),
                .folder = rows.id<EntryId>(row, 1),
                .kind = rows.id<inventory::EntryKind>(row, 2),
                .name = rows.text(row, 3),
                .made_at = time_of(rows.integer(row, 4)),
                .changed_at = time_of(rows.integer(row, 5)),
                .maker = rows.id<PersonId>(row, 6),
                .allowed = Rights::from_bits(rows.id<std::uint8_t>(row, 7)),
                .next_owner = Rights::from_bits(rows.id<std::uint8_t>(row, 8)),
                .thrown_from = rows.optional_id<EntryId>(row, 10)};
    if (!rows.is_null(row, 9)) {
        entry.content = inventory::ContentHash{rows.key(row, 9)};
    }
    return entry;
}

/// One column of all entries.
template <typename Get>
auto column(const std::vector<Entry>& entries, Get&& get) {
    std::vector<decltype(get(entries.front()))> values;
    values.reserve(entries.size());
    for (const auto& entry : entries) {
        values.push_back(get(entry));
    }
    return values;
}

}  // namespace

std::vector<Entry> EntryRows::load() {
    const auto sql =
        "SELECT entry, folder, kind, name, made_at, changed_at, maker, allowed, next_owner, "
        "content, thrown_from FROM " +
        table_ + " WHERE " + column_ + " = $1 ORDER BY entry";
    const auto rows = connection_.run(sql.c_str(), Parameters{number_});
    std::vector<Entry> entries;
    entries.reserve(static_cast<std::size_t>(rows.size()));
    for (int i = 0; i < rows.size(); ++i) {
        entries.push_back(entry_of(rows, i));
    }
    return entries;
}

void EntryRows::put(const std::vector<Entry>& entries) {
    if (entries.empty()) {
        return;
    }
    using Key = std::optional<Sha256::Digest>;
    const auto seconds = [](land::Time time) -> std::int64_t {
        return time.time_since_epoch().count();
    };
    const Parameters values{
        number_,
        column(entries, [](const Entry& one) { return one.id; }),
        column(entries, [](const Entry& one) { return one.folder; }),
        column(entries, [](const Entry& one) { return one.kind; }),
        column(entries, [](const Entry& one) { return one.name; }),
        column(entries, [&](const Entry& one) { return seconds(one.made_at); }),
        column(entries, [&](const Entry& one) { return seconds(one.changed_at); }),
        column(entries, [](const Entry& one) { return one.maker; }),
        column(entries, [](const Entry& one) { return one.allowed.bits(); }),
        column(entries, [](const Entry& one) { return one.next_owner.bits(); }),
        column(entries, [](const Entry& one) { return one.content ? Key{one.content->bytes} : Key{}; }),
        column(entries, [](const Entry& one) { return one.thrown_from; })};
    const auto sql =
        "INSERT INTO " + table_ + " (" + column_ + ", entry, folder, kind, name, made_at, changed_at, "
        "maker, allowed, next_owner, content, thrown_from) "
        "SELECT $1, e.entry, e.folder, e.kind, e.name, e.made_at, e.changed_at, "
        // Nobody writes down a maker again who is no more.
        "coalesce(people.person, 0), e.allowed, e.next_owner, e.content, e.thrown_from "
        "FROM unnest($2::bigint[], $3::bigint[], $4::smallint[], $5::text[], "
        "$6::bigint[], $7::bigint[], $8::bigint[], $9::smallint[], $10::smallint[], "
        "$11::bytea[], $12::bigint[]) AS e(entry, folder, kind, name, made_at, changed_at, "
        "maker, allowed, next_owner, content, thrown_from) "
        "LEFT JOIN people ON people.person = e.maker "
        "ON CONFLICT (" + column_ + ", entry) DO UPDATE SET folder = excluded.folder, "
        "name = excluded.name, changed_at = excluded.changed_at, allowed = excluded.allowed, "
        "next_owner = excluded.next_owner, content = excluded.content, "
        "thrown_from = excluded.thrown_from";
    connection_.run(sql.c_str(), values);
}

void EntryRows::remove(const std::vector<EntryId>& gone) {
    if (!gone.empty()) {
        const auto sql = "DELETE FROM " + table_ + " WHERE " + column_ +
                         " = $1 AND entry = ANY($2::bigint[])";
        connection_.run(sql.c_str(), Parameters{number_, gone});
    }
}

}  // namespace vw::storage
