#include <VWClientCore/Inventory/InventoryLink.hpp>

namespace vw::client {

InventoryLink::View InventoryLink::view() const {
    const std::scoped_lock lock{mutex_};
    return view_;
}

void InventoryLink::look_at(inventory::InventoryLook what) {
    const std::scoped_lock lock{mutex_};
    look_ = std::move(what);
    has_new_look_ = true;
}

std::uint64_t InventoryLink::wish(Wish wish) {
    const std::scoped_lock lock{mutex_};
    const auto number = ++last_number_;
    if (is_visiting_) {
        orders_.push_back({.number = number, .wish = std::move(wish)});
    } else {
        keep(number, {.is_lost = true});
    }
    return number;
}

std::optional<InventoryOutcome> InventoryLink::take_outcome(std::uint64_t number) {
    const std::scoped_lock lock{mutex_};
    const auto found = outcomes_.extract(number);
    return found.empty() ? std::nullopt : std::optional{std::move(found.mapped())};
}

void InventoryLink::begin_visit() {
    const std::scoped_lock lock{mutex_};
    is_visiting_ = true;
    has_new_look_ = true;
}

void InventoryLink::end_visit() {
    const std::scoped_lock lock{mutex_};
    is_visiting_ = false;
    for (const auto& order : std::exchange(orders_, {})) {
        keep(order.number, {.is_lost = true});
    }
    auto view = *view_;
    view.is_connected = false;
    view_ = std::make_shared<const InventoryView>(std::move(view));
}

void InventoryLink::show(View view) {
    const std::scoped_lock lock{mutex_};
    view_ = std::move(view);
}

std::vector<InventoryLink::Order> InventoryLink::take_orders() {
    const std::scoped_lock lock{mutex_};
    return std::exchange(orders_, {});
}

void InventoryLink::settle(std::uint64_t number, InventoryOutcome outcome) {
    const std::scoped_lock lock{mutex_};
    keep(number, std::move(outcome));
}

std::optional<inventory::InventoryLook> InventoryLink::take_look() {
    const std::scoped_lock lock{mutex_};
    return std::exchange(has_new_look_, false) ? std::optional{look_} : std::nullopt;
}

void InventoryLink::keep(std::uint64_t number, InventoryOutcome outcome) {
    outcomes_.insert_or_assign(number, std::move(outcome));
    if (outcomes_.size() > kMostOutcomes) {
        outcomes_.erase(outcomes_.begin());
    }
}

}  // namespace vw::client
