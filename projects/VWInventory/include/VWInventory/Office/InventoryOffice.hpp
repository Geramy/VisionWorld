#pragma once

#include <VWInventory/Office/InventoryNews.hpp>
#include <VWInventory/Office/StoreThread.hpp>
#include <VWInventory/Rules/InventoryRules.hpp>

#include <chrono>
#include <cstddef>
#include <memory>
#include <optional>
#include <random>
#include <unordered_map>
#include <utility>
#include <vector>

namespace vw::inventory {

/// The one place where inventories change. It holds those of the people who are here. Each
/// request is checked against all that came before it, and is true once it is stored.
template <typename Store>
class InventoryOffice {
public:
    explicit InventoryOffice(std::shared_ptr<Store> store, const InventoryLimits& limits = {},
                             std::size_t max_waiting = StoreThread<Store>::kMaxWaiting)
        : limits_(limits), thread_(std::move(store), max_waiting) {}

    /// Someone needs their inventory, on one device or on one more. `settle` tells when it
    /// is there.
    void open(PersonId owner) {
        auto& one = inventories_[owner];
        if (one.users++ == 0 && !one.ledger && !one.is_loading) {
            load(owner, one);
        }
    }

    /// The other end of `open`.
    void close(PersonId owner) {
        const auto found = inventories_.find(owner);
        if (found != inventories_.end() && found->second.users > 0) {
            --found->second.users;
            forget_if_done(found);
        }
    }

    /// Null until it is loaded. The pointer holds until the next `settle` or `close`.
    [[nodiscard]] const InventoryLedger* find(PersonId owner) const {
        const auto found = inventories_.find(owner);
        return found == inventories_.end() || found->second.is_lost || !found->second.ledger
                   ? nullptr
                   : &*found->second.ledger;
    }

    /// Takes a request, such as `run(ann, now, &InventoryRules::rename, id, name)`. Returns a
    /// ticket that `settle` will name, or why it is refused.
    template <typename... Wanted, typename... Given>
    land::Outcome<Ticket> run(PersonId owner, land::Time now,
                              InventoryRules::Result (InventoryRules::*rule)(Wanted...) const,
                              const Given&... given) {
        if (find(owner) == nullptr || !thread_.has_room()) {
            return land::Refusal::Busy;
        }
        auto& ledger = *inventories_.at(owner).ledger;
        auto edits = (InventoryRules{ledger.base(now, limits_)}.*rule)(given...);
        if (!edits) {
            return edits.refusal();
        }
        const auto ticket = next_ticket();
        thread_.add(SaveErrand{ledger.add(ticket, *std::move(edits), random_())});
        return ticket;
    }

    /// Asks for what is in an item.
    land::Outcome<Ticket> read(PersonId owner, EntryId item) {
        const auto* ledger = find(owner);
        const auto* entry = ledger == nullptr ? nullptr : ledger->tree().find(item);
        if (entry == nullptr || !entry->content) {
            return land::Refusal::NoSuchEntry;
        }
        if (!thread_.has_room()) {
            return land::Refusal::Busy;
        }
        const auto ticket = next_ticket();
        thread_.add(ReadErrand{ticket, *entry->content});
        return ticket;
    }

    /// See IInventoryStore::clear_after.
    void clear_after(PersonId gone) { thread_.add(ClearErrand{gone}); }

    /// Asks which of these nobody keeps.
    void find_unused(std::vector<things::ModelForm> models) {
        thread_.add(UnusedErrand{std::move(models)});
    }

    /// What happened since the last call. Call it every tick.
    [[nodiscard]] std::vector<InventoryNews> settle() {
        std::vector<InventoryNews> all;
        for (auto& news : thread_.take_news()) {
            std::visit([&](auto& one) { take(std::move(one), all); }, news);
        }
        return all;
    }

    /// Waits until everything is stored. False when that takes too long.
    [[nodiscard]] bool finish(std::chrono::milliseconds timeout) { return thread_.drain(timeout); }

private:
    struct Inventory {
        std::size_t users = 0;
        bool is_loading = false;
        /// A change was not stored, so what came after it is wrong too.
        bool is_lost = false;
        std::optional<InventoryLedger> ledger;
    };
    using Inventories = std::unordered_map<PersonId, Inventory, land::KeyHash>;

    void load(PersonId owner, Inventory& one) {
        one.is_loading = true;
        one.is_lost = false;
        one.ledger.reset();
        thread_.add(LoadErrand{owner});
    }

    void forget_if_done(typename Inventories::iterator found) {
        const auto& one = found->second;
        if (one.users == 0 && !one.is_loading && (!one.ledger || one.ledger->waiting() == 0)) {
            inventories_.erase(found);
        }
    }

    void take(Loaded loaded, std::vector<InventoryNews>& all) {
        const auto found = inventories_.find(loaded.owner);
        found->second.is_loading = false;
        found->second.ledger.emplace(loaded.owner, loaded.inventory);
        all.emplace_back(InventoryReady{loaded.owner});
        bring_back(loaded.owner);
        forget_if_done(found);
    }

    void take(const Saved& saved, std::vector<InventoryNews>& all) {
        const auto found = inventories_.find(saved.owner);
        auto& one = found->second;
        auto oldest = one.ledger->take_oldest();
        RequestSettled settled{oldest.ticket, saved.owner, oldest.change, std::move(oldest.left)};
        if (saved.result != land::Saving::Saved) {
            settled.outcome = saved.result == land::Saving::Overtaken && !one.is_lost
                                  ? land::Refusal::Overtaken
                                  : land::Refusal::NotStored;
            one.is_lost = true;
        } else {
            deliver((*settled.outcome)->edits);
        }
        all.emplace_back(std::move(settled));
        if (one.is_lost && one.ledger->waiting() == 0) {
            load(saved.owner, one);
        }
        forget_if_done(found);
    }

    /// Tells the other person, if they are here. Otherwise the store does when they come.
    void deliver(const InventoryEdits& edits) {
        const auto hand_over = [&](Gift gift) {
            const auto receiver = gift.receiver;
            if (find(receiver) != nullptr) {
                inventories_.at(receiver).ledger->receive(std::move(gift));
                bring_back(receiver);
            }
        };
        if (edits.given) {
            hand_over(*edits.given);
        }
        if (edits.refused && edits.refused->is_moved) {
            hand_over(sent_back(*edits.refused));
        }
    }

    /// Puts what nobody wanted back into its owner's inventory. What finds no room now goes
    /// on waiting.
    void bring_back(PersonId owner) {
        const auto gifts = find(owner)->gifts();
        for (const auto& gift : gifts) {
            if (gift.is_back) {
                static_cast<void>(run(owner, {}, &InventoryRules::take, gift));
            }
        }
    }

    static void take(WasRead read, std::vector<InventoryNews>& all) {
        all.emplace_back(std::move(read));
    }
    static void take(FoundUnused found, std::vector<InventoryNews>& all) {
        all.emplace_back(std::move(found));
    }
    static void take(Cleared, std::vector<InventoryNews>&) {}

    [[nodiscard]] Ticket next_ticket() { return Ticket{++last_ticket_}; }

    InventoryLimits limits_;
    Inventories inventories_;
    std::uint64_t last_ticket_ = 0;
    std::mt19937_64 random_{std::uint64_t{std::random_device{}()} << 32U | std::random_device{}()};
    /// Last, so that it stops before the rest goes away.
    StoreThread<Store> thread_;
};

}  // namespace vw::inventory
