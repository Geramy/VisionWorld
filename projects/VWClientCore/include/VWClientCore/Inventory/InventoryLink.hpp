#pragma once

#include <VWClientCore/Inventory/InventoryOutcome.hpp>
#include <VWClientCore/Inventory/InventoryView.hpp>
#include <VWShared/Inventory/InventoryRequest.hpp>

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

namespace vw::client {

/// Carries what the player wants of their inventory to the network thread, and what the
/// server says back. Any thread may call anything: each call holds the lock only to swap a
/// pointer or a few words.
class InventoryLink {
public:
    using View = std::shared_ptr<const InventoryView>;
    /// Something to do, or the item to read.
    using Wish = std::variant<inventory::InventoryRequest, inventory::EntryId>;
    struct Order {
        std::uint64_t number = 0;
        Wish wish;
    };

    /// Never null. It stays as it is when something new comes.
    [[nodiscard]] View view() const;
    /// For the number on the button.
    [[nodiscard]] std::uint32_t gift_count() const {
        return static_cast<std::uint32_t>(view()->gifts.size());
    }
    /// What to show from now on, also after the connection was lost and came back.
    void look_at(inventory::InventoryLook what);
    /// Returns the number under which `take_outcome` knows it.
    std::uint64_t wish(Wish wish);
    /// Empty while it is under way. An outcome is there once, and not for ever.
    [[nodiscard]] std::optional<InventoryOutcome> take_outcome(std::uint64_t number);

    /// For the network thread. What was wanted without a connection is lost at once, as it
    /// would come as a surprise later.
    void begin_visit();
    void end_visit();
    void show(View view);
    [[nodiscard]] std::vector<Order> take_orders();
    void settle(std::uint64_t number, InventoryOutcome outcome);
    /// Empty when it is the same as at the last call.
    [[nodiscard]] std::optional<inventory::InventoryLook> take_look();

private:
    static constexpr std::size_t kMostOutcomes = 100;

    void keep(std::uint64_t number, InventoryOutcome outcome);

    mutable std::mutex mutex_;
    View view_ = std::make_shared<const InventoryView>();
    inventory::InventoryLook look_{};
    bool has_new_look_ = false;
    bool is_visiting_ = false;
    std::uint64_t last_number_ = 0;
    std::vector<Order> orders_;
    std::map<std::uint64_t, InventoryOutcome> outcomes_;
};

}  // namespace vw::client
