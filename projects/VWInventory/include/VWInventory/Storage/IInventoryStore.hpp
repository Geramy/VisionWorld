#pragma once

#include <VWInventory/Storage/InventoryChange.hpp>
#include <VWInventory/Storage/StoredInventory.hpp>
#include <VWLand/Storage/Saving.hpp>
#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Things/ModelForm.hpp>

#include <cstddef>
#include <optional>
#include <vector>

namespace vw::inventory {

/// CRTP base of what keeps inventories when the server stops. Derived provides:
///   std::optional<StoredInventory> do_load(PersonId owner);
///   land::Saving do_save(const InventoryChange& change);
///   std::optional<ByteBuffer> do_read(const ContentHash& hash);
///   bool do_clear_after(PersonId gone);
///   std::optional<Models> do_unused_of(const Models& models);
/// All may take long, so they do not belong on the thread of the world's tick.
template <typename Derived>
class IInventoryStore {
public:
    /// What people imported.
    using Models = std::vector<things::ModelForm>;

    /// More do not wait for one person. Who gives them one more is told `Impossible`.
    static constexpr std::size_t kMostGifts = 50;

    /// Empty when nobody answers. Someone who never had anything gets nothing.
    [[nodiscard]] std::optional<StoredInventory> load(PersonId owner) {
        return self().do_load(owner);
    }

    /// After `Unreachable`, the same change can be tried again, also when it was kept.
    [[nodiscard]] land::Saving save(const InventoryChange& change) { return self().do_save(change); }

    /// Empty when nobody answers. Nothing for a content that is not there.
    [[nodiscard]] std::optional<ByteBuffer> read(const ContentHash& hash) {
        return self().do_read(hash);
    }

    /// For someone who is no more: their inventory, their gifts, and contents that nobody has
    /// now. What may not be copied goes back to the friend who gave it. Also does what was
    /// left undone for others before, so nobody, 0, will do. False when nobody answers.
    [[nodiscard]] bool clear_after(PersonId gone) { return self().do_clear_after(gone); }

    /// Those of them that lie in no inventory and no gift, and that nobody has at home. Empty
    /// when nobody answers.
    [[nodiscard]] std::optional<Models> unused_of(const Models& models) {
        return self().do_unused_of(models);
    }

protected:
    IInventoryStore() = default;
    ~IInventoryStore() = default;
    IInventoryStore(const IInventoryStore&) = default;
    IInventoryStore& operator=(const IInventoryStore&) = default;

private:
    [[nodiscard]] Derived& self() { return static_cast<Derived&>(*this); }
};

}  // namespace vw::inventory
