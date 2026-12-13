#pragma once

#include "TestDatabase.hpp"

#include <VWInventory/Office/InventoryLedger.hpp>
#include <VWStorage/Inventory/PostgresInventoryStore.hpp>

#include <chrono>
#include <cstdint>
#include <random>
#include <string>
#include <string_view>
#include <utility>

namespace vw::storage {

/// Keeps the inventory of one person in one server.
class InventoryWorld {
public:
    using Rules = inventory::InventoryRules;
    using Change = inventory::InventoryLedger::Change;

    InventoryWorld(DatabaseAddress address, PersonId owner)
        : owner_(owner),
          store_(std::move(address), [this](const std::string& problem) { problem_ = problem; }),
          ledger_(owner, loaded()) {}

    InventoryWorld(const InventoryWorld&) = delete;
    InventoryWorld& operator=(const InventoryWorld&) = delete;

    /// Carries out a request without storing it.
    template <typename... Wanted, typename... Given>
    Change edit(Rules::Result (Rules::*rule)(Wanted...) const, const Given&... given) {
        auto edits = (Rules{ledger_.base(kTime, {})}.*rule)(given...);
        EXPECT_TRUE(edits);
        return ledger_.add(inventory::Ticket{}, edits ? *edits : inventory::InventoryEdits{},
                           std::random_device{}());
    }

    template <typename... Wanted, typename... Given>
    land::Saving run(Rules::Result (Rules::*rule)(Wanted...) const, const Given&... given) {
        return store_.save(*edit(rule, given...));
    }

    inventory::EntryId note(const std::string& name, std::string_view words) {
        const auto change = edit(&Rules::keep, inventory::kTop, inventory::EntryKind::Note, name,
                                 bytes_of(words));
        EXPECT_EQ(store_.save(*change), land::Saving::Saved) << problem_;
        return change->edits.entries.put.front().id;
    }

    [[nodiscard]] static ByteBuffer bytes_of(std::string_view words) {
        const auto bytes = std::as_bytes(std::span{words});
        return {bytes.begin(), bytes.end()};
    }

    [[nodiscard]] inventory::StoredInventory loaded() {
        const auto stored = store_.load(owner_);
        EXPECT_TRUE(stored) << problem_;
        return stored.value_or(inventory::StoredInventory{});
    }
    [[nodiscard]] PostgresInventoryStore& store() { return store_; }
    [[nodiscard]] const inventory::EntryTree& tree() const { return ledger_.tree(); }
    [[nodiscard]] const std::string& problem() const { return problem_; }

private:
    static constexpr land::Time kTime{std::chrono::seconds{1'000'000}};

    PersonId owner_;
    std::string problem_;
    PostgresInventoryStore store_;
    inventory::InventoryLedger ledger_;
};

}  // namespace vw::storage
