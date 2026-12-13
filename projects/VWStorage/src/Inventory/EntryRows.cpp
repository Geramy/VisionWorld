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

std::vector<Entry> EntryRows::load(PersonId owner) {
    const auto rows = connection_.run(
        "SELECT entry, folder, kind, name, made_at, changed_at, maker, allowed, next_owner, "
        "content, thrown_from FROM inventory_entries WHERE person = $1",
        Parameters{owner});
    std::vector<Entry> entries;
    entries.reserve(static_cast<std::size_t>(rows.size()));
    for (int i = 0; i < rows.size(); ++i) {
        entries.push_back(entry_of(rows, i));
    }
    return entries;
}

void EntryRows::put(PersonId owner, const std::vector<Entry>& entries) {
    if (entries.empty()) {
        return;
    }
    using Key = std::optional<Sha256::Digest>;
    const auto seconds = [](land::Time time) -> std::int64_t {
        return time.time_since_epoch().count();
    };
    const Parameters values{
        owner,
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
    connection_.run(
        "INSERT INTO inventory_entries (person, entry, folder, kind, name, made_at, changed_at, "
        "maker, allowed, next_owner, content, thrown_from) "
        "SELECT $1, * FROM unnest($2::bigint[], $3::bigint[], $4::smallint[], $5::text[], "
        "$6::bigint[], $7::bigint[], $8::bigint[], $9::smallint[], $10::smallint[], "
        "$11::bytea[], $12::bigint[]) "
        "ON CONFLICT (person, entry) DO UPDATE SET folder = excluded.folder, "
        "name = excluded.name, changed_at = excluded.changed_at, allowed = excluded.allowed, "
        "next_owner = excluded.next_owner, content = excluded.content, "
        "thrown_from = excluded.thrown_from",
        values);
}

void EntryRows::remove(PersonId owner, const std::vector<EntryId>& gone) {
    if (!gone.empty()) {
        connection_.run(
            "DELETE FROM inventory_entries WHERE person = $1 AND entry = ANY($2::bigint[])",
            Parameters{owner, gone});
    }
}

}  // namespace vw::storage
