#include <VWStorage/Inventory/GiftRows.hpp>

#include <VWInventory/Storage/IInventoryStore.hpp>
#include <VWStorage/Inventory/EntryRows.hpp>
#include <VWStorage/Inventory/PostgresInventoryStore.hpp>
#include <VWStorage/Postgres/Parameters.hpp>

#include <cstdint>

namespace vw::storage {

using inventory::Gift;

std::vector<Gift> GiftRows::load_for(PersonId receiver) {
    const auto rows = connection_.run(
        "SELECT gift, giver, is_moved, is_back FROM gifts WHERE receiver = $1 ORDER BY given_at",
        Parameters{receiver});
    std::vector<Gift> gifts;
    for (int i = 0; i < rows.size(); ++i) {
        const auto id = rows.id<inventory::GiftId>(i, 0);
        gifts.push_back({.id = id,
                         .giver = rows.id<PersonId>(i, 1),
                         .receiver = receiver,
                         .is_moved = rows.boolean(i, 2),
                         .is_back = rows.boolean(i, 3),
                         .entries = EntryRows{connection_, id}.load()});
    }
    return gifts;
}

bool GiftRows::add(const Gift& gift) {
    const auto added = connection_.run(
        "INSERT INTO gifts (gift, giver, receiver, is_moved, is_back) "
        "SELECT $1, $2, $3, $4, $5 WHERE (SELECT count(*) FROM gifts WHERE receiver = $3) < $6",
        Parameters{gift.id, gift.giver, gift.receiver, gift.is_moved, gift.is_back,
                   static_cast<std::int64_t>(PostgresInventoryStore::kMostGifts)});
    if (added.changed() != 1) {
        return false;
    }
    EntryRows{connection_, gift.id}.put(gift.entries);
    return true;
}

bool GiftRows::remove(const Gift& gift) {
    return connection_
               .run("DELETE FROM gifts WHERE gift = $1 AND receiver = $2",
                    Parameters{gift.id, gift.receiver})
               .changed() == 1;
}

bool GiftRows::send_back(const Gift& gift) {
    return connection_
               .run("UPDATE gifts SET receiver = giver, is_back = true "
                    "WHERE gift = $1 AND receiver = $2",
                    Parameters{gift.id, gift.receiver})
               .changed() == 1;
}

}  // namespace vw::storage
