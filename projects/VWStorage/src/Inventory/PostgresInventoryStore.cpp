#include <VWStorage/Inventory/PostgresInventoryStore.hpp>

#include <VWShared/Packets/Objects/ModelWire.hpp>
#include <VWStorage/Inventory/EntryRows.hpp>
#include <VWStorage/Inventory/GiftRows.hpp>
#include <VWStorage/Postgres/Transaction.hpp>

#include <cstdint>

namespace vw::storage {
namespace {

constexpr auto kDeleteUnused =
    "DELETE FROM contents WHERE hash = ANY($1::bytea[]) AND NOT EXISTS "
    "(SELECT 1 FROM inventory_entries WHERE content = contents.hash) AND NOT EXISTS "
    "(SELECT 1 FROM gift_entries WHERE content = contents.hash)";

}  // namespace

using inventory::ContentHash;
using inventory::InventoryChange;
using land::Saving;

std::optional<inventory::StoredInventory> PostgresInventoryStore::do_load(PersonId owner) {
    try {
        auto& open = link_.open();
        // Both questions see the same moment.
        Transaction transaction{open, "BEGIN ISOLATION LEVEL REPEATABLE READ READ ONLY"};
        inventory::StoredInventory stored;
        const auto head = open.run(
            "SELECT version, mark, last_id FROM inventories WHERE person = $1", Parameters{owner});
        if (head.size() == 1) {
            stored = {.stamp = {.version = head.id<std::uint64_t>(0, 0),
                                .mark = head.id<std::uint64_t>(0, 1)},
                      .last_id = head.id<std::uint64_t>(0, 2),
                      .entries = EntryRows{open, owner}.load()};
        }
        stored.gifts = GiftRows{open}.load_for(owner);
        transaction.commit();
        link_.note({});
        return stored;
    } catch (const DatabaseError& error) {
        failed(error);
        return std::nullopt;
    }
}

Saving PostgresInventoryStore::do_save(const InventoryChange& change) {
    try {
        const auto result = write(change);
        link_.note({});
        if (result == Saving::Saved) {
            forget_unused(change.released);
        }
        return result;
    } catch (const DatabaseError& error) {
        return failed(error);
    }
}

std::optional<ByteBuffer> PostgresInventoryStore::do_read(const ContentHash& hash) {
    try {
        const auto rows = link_.open().run("SELECT bytes FROM contents WHERE hash = $1",
                                           Parameters{hash.bytes});
        link_.note({});
        const auto bytes = rows.size() == 0 ? ByteView{} : rows.bytes(0, 0);
        return ByteBuffer{bytes.begin(), bytes.end()};
    } catch (const DatabaseError& error) {
        failed(error);
        return std::nullopt;
    }
}

bool PostgresInventoryStore::do_clear_after(PersonId) {
    try {
        auto& open = link_.open();
        for (const auto* sql :
             {"UPDATE inventory_entries SET maker = 0 WHERE maker <> 0 AND NOT EXISTS "
              "(SELECT 1 FROM people WHERE person = maker)",
              "UPDATE gift_entries SET maker = 0 WHERE maker <> 0 AND NOT EXISTS "
              "(SELECT 1 FROM people WHERE person = maker)"}) {
            open.run(sql);
        }
        Transaction transaction{open};
        // Whoever is about to use one of them waits for its row. The second statement then
        // sees all that others did before this one locked it.
        const auto rows = open.run(
            "SELECT hash FROM contents WHERE NOT EXISTS "
            "(SELECT 1 FROM inventory_entries WHERE content = contents.hash) AND NOT EXISTS "
            "(SELECT 1 FROM gift_entries WHERE content = contents.hash) FOR UPDATE SKIP LOCKED");
        std::vector<std::optional<Sha256::Digest>> unused;
        for (int i = 0; i < rows.size(); ++i) {
            unused.emplace_back(rows.key(i, 0));
        }
        open.run(kDeleteUnused, Parameters{unused});
        transaction.commit();
        link_.note({});
        return true;
    } catch (const DatabaseError& error) {
        return failed(error) != Saving::Unreachable;
    }
}

std::optional<PostgresInventoryStore::Models> PostgresInventoryStore::do_unused_of(
    const Models& models) {
    std::vector<std::optional<Sha256::Digest>> files;
    std::vector<std::optional<Sha256::Digest>> contents;
    for (const auto& model : models) {
        files.emplace_back(model.file);
        contents.emplace_back(ContentHash::of(packets::ModelWire::bytes_of(model)).bytes);
    }
    try {
        const auto rows = link_.open().run(
            "SELECT asked.place FROM unnest($1::bytea[], $2::bytea[]) WITH ORDINALITY "
            "AS asked (file, content, place) WHERE NOT EXISTS "
            "(SELECT 1 FROM contents WHERE hash = asked.content) AND NOT EXISTS "
            "(SELECT 1 FROM things_at_home WHERE model = asked.file) ORDER BY asked.place",
            Parameters{files, contents});
        link_.note({});
        Models unused;
        for (int i = 0; i < rows.size(); ++i) {
            unused.push_back(models.at(rows.id<std::size_t>(i, 0) - 1));
        }
        return unused;
    } catch (const DatabaseError& error) {
        failed(error);
        return std::nullopt;
    }
}

Saving PostgresInventoryStore::write(const InventoryChange& change) {
    auto& open = link_.open();
    Transaction transaction{open};
    if (!take_over(change)) {
        const auto row =
            open.run("SELECT mark FROM inventories WHERE person = $1", Parameters{change.owner});
        const auto was_kept = row.size() == 1 && row.id<std::uint64_t>(0, 0) == change.after.mark;
        return was_kept ? Saving::Saved : Saving::Overtaken;
    }
    for (const auto& content : change.edits.contents) {
        // The update changes nothing, but nobody can delete the row until this is done.
        open.run("INSERT INTO contents (hash, bytes) VALUES ($1, $2) "
                 "ON CONFLICT (hash) DO UPDATE SET hash = excluded.hash",
                 Parameters{content.hash.bytes, ByteView{content.bytes}});
    }
    EntryRows rows{open, change.owner};
    rows.put(change.edits.entries.put);
    rows.remove(change.edits.entries.gone);
    if (!move_gifts(change.edits)) {
        return Saving::Impossible;
    }
    transaction.commit();
    return Saving::Saved;
}

bool PostgresInventoryStore::take_over(const InventoryChange& change) {
    const auto& [version, mark] = change.after;
    if (change.before == inventory::InventoryStamp{}) {
        return link_.open()
                   .run("INSERT INTO inventories (person, version, mark, last_id) "
                        "VALUES ($1, $2, $3, $4) ON CONFLICT DO NOTHING",
                        Parameters{change.owner, version, mark, change.last_id})
                   .changed() == 1;
    }
    return link_.open()
               .run("UPDATE inventories SET version = $2, mark = $3, last_id = $4 "
                    "WHERE person = $1 AND version = $5 AND mark = $6",
                    Parameters{change.owner, version, mark, change.last_id, change.before.version,
                               change.before.mark})
               .changed() == 1;
}

bool PostgresInventoryStore::move_gifts(const inventory::InventoryEdits& edits) {
    GiftRows gifts{link_.open()};
    if (edits.given && !gifts.add(*edits.given)) {
        return false;
    }
    if (edits.taken && !gifts.remove(*edits.taken)) {
        return false;
    }
    return !edits.refused || (edits.refused->is_moved ? gifts.send_back(*edits.refused)
                                                      : gifts.remove(*edits.refused));
}

void PostgresInventoryStore::forget_unused(const std::vector<ContentHash>& hashes) {
    if (hashes.empty()) {
        return;
    }
    std::vector<std::optional<Sha256::Digest>> keys;
    for (const auto& hash : hashes) {
        keys.emplace_back(hash.bytes);
    }
    try {
        link_.open().run(kDeleteUnused, Parameters{keys});
    } catch (const DatabaseError& error) {
        // Someone else may just have taken one of them. The change itself is kept.
        if (error.kind() == DatabaseError::Kind::TryAgain) {
            link_.drop();
        }
    }
}

Saving PostgresInventoryStore::failed(const DatabaseError& error) {
    link_.note(error.what());
    if (error.kind() == DatabaseError::Kind::TryAgain) {
        link_.drop();
        return Saving::Unreachable;
    }
    return error.kind() == DatabaseError::Kind::Overtaken ? Saving::Overtaken : Saving::Impossible;
}

}  // namespace vw::storage
