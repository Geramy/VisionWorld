#pragma once

#include <VWClientCore/Things/CityThing.hpp>
#include <VWClientCore/Things/KnownThings.hpp>

#include <algorithm>
#include <vector>

namespace vw::client {

/// The things around the player at one moment.
struct ThingsMoment {
    /// What the server told about. Those in `hidden` are in `own`, or about to go.
    KnownThings::Squares squares{};
    /// As the player has just put them. One that is new has no id yet.
    std::vector<CityThing> own{};
    /// Sorted.
    std::vector<ThingId> hidden{};
    /// The id of the player, or 0 for a guest.
    PersonId player{};

    [[nodiscard]] bool is_own(const things::Thing& thing) const {
        return thing.owner == player && player != PersonId{};
    }

    /// Calls `show(city, thing)` for each that is to be seen.
    template <typename Show>
    void for_each(const Show& show) const {
        for (const auto& [square, things] : squares) {
            for (const auto& thing : *things) {
                if (!std::ranges::binary_search(hidden, thing.id)) {
                    show(square.city, thing);
                }
            }
        }
        for (const auto& [city, thing] : own) {
            show(city, thing);
        }
    }
};

}  // namespace vw::client
