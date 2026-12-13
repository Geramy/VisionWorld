#pragma once

#include <VWClientCore/Inventory/InventoryLink.hpp>
#include <VWClientCore/World/WorldClient.hpp>

#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <utility>
#include <variant>

namespace vw::client {

/// The network thread's end of an `InventoryLink`, for one visit.
class InventoryErrand {
public:
    /// A folder that is still arriving is shown so often, in calls of `run`. A large one
    /// would keep the network thread busy otherwise.
    static constexpr int kRunsPerPartialView = 15;

    /// `link` must outlive this.
    explicit InventoryErrand(InventoryLink& link) : link_(link) { link_.begin_visit(); }
    InventoryErrand(const InventoryErrand&) = delete;
    InventoryErrand& operator=(const InventoryErrand&) = delete;

    /// Nobody will answer any more.
    ~InventoryErrand() {
        for (const auto& [request, number] : asked_) {
            link_.settle(number, {.is_lost = true});
        }
        link_.end_visit();
    }

    /// Call it after the client has received.
    template <typename Transport>
    void run(WorldClient<Transport>& client) {
        if (!client.is_joined()) {
            return;
        }
        if (const auto what = link_.take_look()) {
            client.ask(*what);
        }
        for (const auto& order : link_.take_orders()) {
            if (const auto why = refusal_of(order.wish)) {
                link_.settle(order.number, {.refusal = why});
                continue;
            }
            const auto request = std::visit([&](const auto& wish) { return client.ask(wish); },
                                            order.wish);
            asked_.emplace(request, order.number);
        }
        for (const auto& answer : client.known().land.take_answers_to(asked_)) {
            settle(answer.request(), {.refusal = answer.refusal(),
                                      .made = inventory::EntryId{answer.made()}});
        }
        for (const auto& content : client.known().inventory.take_contents()) {
            settle(content.request(), {.content = content.bytes()});
        }
        show(client);
    }

private:
    /// Such a packet would be thrown away without an answer.
    [[nodiscard]] static std::optional<land::Refusal> refusal_of(const InventoryLink::Wish& wish) {
        const auto* request = std::get_if<inventory::InventoryRequest>(&wish);
        return request == nullptr || packets::VWInventoryRequestPacket::can_carry(*request)
                   ? std::nullopt
                   : std::optional{land::Refusal::BadContent};
    }

    void settle(std::uint32_t request, InventoryOutcome outcome) {
        if (const auto found = asked_.extract(request)) {
            link_.settle(found.mapped(), std::move(outcome));
        }
    }

    template <typename Transport>
    void show(WorldClient<Transport>& client) {
        const auto& known = client.known().inventory;
        ++runs_since_view_;
        const auto is_new = !has_shown_ || known.change_count() != shown_changes_;
        if (!is_new || (has_shown_ && !known.is_complete() && runs_since_view_ < kRunsPerPartialView)) {
            return;
        }
        has_shown_ = true;
        shown_changes_ = known.change_count();
        runs_since_view_ = 0;
        auto view = known.view();
        view.is_connected = true;
        view.is_guest = !client.known_land().person_of(client.player());
        link_.show(std::make_shared<const InventoryView>(std::move(view)));
    }

    InventoryLink& link_;
    /// The numbers of requests and of what the player wanted.
    std::map<std::uint32_t, std::uint64_t> asked_;
    bool has_shown_ = false;
    std::uint64_t shown_changes_ = 0;
    int runs_since_view_ = 0;
};

}  // namespace vw::client
