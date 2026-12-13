#pragma once

#include <VWInventory/Storage/IInventoryStore.hpp>

#include <cstdint>
#include <memory>
#include <variant>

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

/// What a store is to do.
using StoreErrand = std::variant<LoadErrand, SaveErrand, ReadErrand>;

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

/// What came of it.
using StoreNews = std::variant<Loaded, Saved, WasRead>;

}  // namespace vw::inventory
