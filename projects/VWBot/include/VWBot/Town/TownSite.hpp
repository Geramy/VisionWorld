#pragma once

#include <VWBot/Story/Storyteller.hpp>
#include <VWClientCore/Ownership/CityQuestion.hpp>
#include <VWShared/Land/CityGrid.hpp>
#include <VWShared/Land/CityUses.hpp>
#include <VWShared/Land/LandFacts.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <algorithm>
#include <memory>
#include <optional>

namespace vw::bot {

/// The city that the town stands in: the one east of the start, which belongs to all.
struct TownSite {
    /// For somebody not further than 40 km from the start. Empty when there is no such place.
    template <typename Transport>
    [[nodiscard]] static std::optional<land::CityPlace> find(Storyteller<Transport>& story,
                                                             client::WorldClient<Transport>& who) {
        std::shared_ptr<const land::CityUses> uses;
        who.ask(client::CityQuestion{who.own()->position(), land::CityUses::kMostMetres});
        story.expect("the map of cities comes", [&] {
            uses = who.known().land.take_city_uses();
            return uses != nullptr;
        });
        if (!uses) {
            return std::nullopt;
        }
        const auto kept = std::ranges::find(uses->cities, land::CityUse::KeptForAll, &land::CityUses::City::use);
        if (kept == uses->cities.end()) {
            story.complain("the start of the world is not near");
            return std::nullopt;
        }
        const auto next = land::CityGrid{kept->place}.at(1, 0);
        std::optional<packets::VWLandFactsPacket> facts;
        who.ask(things::CityFrame{next}.on_ground(land::CityPlace::kHalfMetres, land::CityPlace::kHalfMetres));
        story.expect("the land beside the start is known", [&] {
            facts = who.known().land.take_facts();
            return facts.has_value();
        });
        if (!facts) {
            return std::nullopt;
        }
        // As the server says it, so that both mean the same to the millimetre.
        const auto offered = facts->facts().city;
        if (metres_between(position_of(offered.middle), position_of(next.middle)) > kAsideMetres) {
            story.complain("another city lies where the town should stand");
            return std::nullopt;
        }
        return offered;
    }

private:
    static constexpr float kAsideMetres = 1.0F;
};

}  // namespace vw::bot
