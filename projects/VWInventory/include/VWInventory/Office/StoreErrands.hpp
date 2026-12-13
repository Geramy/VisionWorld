#pragma once

#include <VWInventory/Storage/IInventoryStore.hpp>

#include <cstdint>
#include <memory>
#include <variant>
#include <vector>

namespace vw::inventory {

/// Stands for something that was asked of an inventory until it is settled.
enum class Ticket : std::uint64_t {};

struct LoadErrand {
    PersonId owner{};
};
struct SaveErrand {
    std::shared_ptr<const InventoryChange> change;
};
struct ReadErrand {
    Ticket ticket{};
    ContentHash hash;
};
struct ClearErrand {
    PersonId gone{};
};

struct UnusedErrand {
    std::vector<things::ModelForm> models;
};

/// What a store is to do.
using StoreErrand = std::variant<LoadErrand, SaveErrand, ReadErrand, ClearErrand, UnusedErrand>;

struct Loaded {
    PersonId owner{};
    StoredInventory inventory;
};
struct Saved {
    PersonId owner{};
    /// Never `Unreachable`, as such a change goes on waiting.
    land::Saving result{};
};
struct WasRead {
    Ticket ticket{};
    ByteBuffer bytes;
};
struct Cleared {};
/// The models that nobody keeps.
struct FoundUnused {
    std::vector<things::ModelForm> models;
};

/// What came of it.
using StoreNews = std::variant<Loaded, Saved, WasRead, Cleared, FoundUnused>;

}  // namespace vw::inventory
