#include <VWInventory/Office/InventoryLedger.hpp>

#include <VWShared/Inventory/HomeFolders.hpp>

#include <algorithm>
#include <utility>

namespace vw::inventory {

InventoryLedger::InventoryLedger(PersonId owner, const StoredInventory& stored)
    : owner_(owner), stamp_(stored.stamp), gifts_(stored.gifts) {
    ids_.continue_after(std::max(stored.last_id, HomeFolders::kFirstOwnId - 1));
    tree_.apply({.put = stored.entries, .gone = {}});
}

InventoryLedger::Change InventoryLedger::add(Ticket ticket, InventoryEdits edits,
                                             std::uint64_t mark) {
    InventoryChange change{.owner = owner_,
                           .before = stamp_,
                           .after = {.version = stamp_.version + 1, .mark = mark},
                           .last_id = ids_.last(),
                           .edits = std::move(edits),
                           .released = {}};
    Waiting waiting{.ticket = ticket, .change = nullptr, .left = {}};
    const auto leaves = [&](EntryId id, const std::optional<ContentHash>& now) {
        if (const auto* old = tree_.find(id)) {
            waiting.left.push_back(old->folder);
            if (old->content && old->content != now) {
                change.released.push_back(*old->content);
            }
        }
    };
    for (const auto& entry : change.edits.entries.put) {
        leaves(entry.id, entry.content);
    }
    for (const auto id : change.edits.entries.gone) {
        leaves(id, std::nullopt);
    }
    if (change.edits.given) {
        // Other numbers than this would not fit into a database.
        change.edits.given->id = GiftId{mark >> 1U};
    }
    for (const auto* settled : {&change.edits.taken, &change.edits.refused}) {
        if (*settled) {
            gift_changes_ += std::erase_if(
                gifts_, [&](const Gift& gift) { return gift.id == (*settled)->id; });
        }
    }
    if (change.edits.refused && !change.edits.refused->is_moved) {
        for (const auto& entry : change.edits.refused->entries) {
            if (entry.content) {
                change.released.push_back(*entry.content);
            }
        }
    }
    const auto unique = [](auto& values) {
        std::ranges::sort(values);
        values.erase(std::ranges::unique(values).begin(), values.end());
    };
    unique(change.released);
    unique(waiting.left);

    tree_.apply(change.edits.entries);
    stamp_ = change.after;
    waiting.change = std::make_shared<const InventoryChange>(std::move(change));
    waiting_.push_back(waiting);
    return waiting.change;
}

const Gift* InventoryLedger::gift(GiftId id) const {
    const auto found = std::ranges::find(gifts_, id, &Gift::id);
    return found == gifts_.end() ? nullptr : &*found;
}

void InventoryLedger::receive(Gift gift) {
    if (this->gift(gift.id) == nullptr) {
        gifts_.push_back(std::move(gift));
        ++gift_changes_;
    }
}

InventoryLedger::Waiting InventoryLedger::take_oldest() {
    auto oldest = std::move(waiting_.front());
    waiting_.pop_front();
    return oldest;
}

}  // namespace vw::inventory
