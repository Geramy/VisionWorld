#pragma once

#include <VWLand/Office/AreaCommands.hpp>
#include <VWLand/Office/Asker.hpp>
#include <VWServer/Ownership/BorderGuard.hpp>
#include <VWServer/Ownership/CityRoom.hpp>
#include <VWShared/Land/LandFacts.hpp>

#include <algorithm>

namespace vw::server {

/// Finds out what someone may do with a piece of land, by trying what they could ask for
/// without doing it.
template <typename Office>
class LandInspector {
public:
    /// The least land that can be split in two.
    static constexpr std::size_t kSmallestToSplit = 8;

    LandInspector(const Office& office, const land::Asker& asker, land::Time now)
        : office_(office), asker_(asker), now_(now) {}

    /// What is under or above `place`, which must be valid. On free ground that is the city
    /// that they could have there.
    [[nodiscard]] land::LandFacts look_at(const wire::WorldPosition& place,
                                          const CityRoom& room) const {
        const auto* site = office_.books().land.sites().at(place);
        const auto kept = things::CityFrame{room.kept_for_all()}.tile_under(place);
        const auto offer = site == nullptr && !kept ? room.offer(place) : std::nullopt;
        const auto city = site != nullptr ? site->place
                          : kept          ? room.kept_for_all()
                          : offer         ? *offer
                                          : land::CityPlace::facing_north(place);
        const auto tile = things::CityFrame{city}.tile_under(place).value_or(land::Tile{});
        land::LandFacts facts{.city = city, .tile = tile, .actions = {land::Action::Enter}};
        const auto* area = site == nullptr ? nullptr : site->ground.at(tile);
        if (area != nullptr) {
            facts.area = area->id;
            facts.actions =
                BorderGuard{office_.permissions(), asker_.person, now_}.rights_on(*area);
        }
        facts.state = state_of(area, facts.actions);
        if (facts.state == land::LandState::Free) {
            facts.claim_refusal =
                kept ? land::Refusal::KeptForAll
                : site == nullptr && !offer
                    ? land::Refusal::NoRoomForCity
                    : office_.refusal_of(asker_, now_, &land::AreaCommands::claim, city, "City");
            add(facts, land::LandOption::Claim, !facts.claim_refusal);
        }
        if (area != nullptr) {
            look_at_rights(*area, site->ground, facts);
        }
        return facts;
    }

private:
    [[nodiscard]] static land::LandState state_of(const land::LandArea* area,
                                                  land::ActionSet actions) {
        if (area != nullptr && area->is_road) {
            return land::LandState::Road;
        }
        if (area == nullptr || !area->owner) {
            return land::LandState::Free;
        }
        return actions.contains(land::Action::Enter) ? land::LandState::Owned
                                                     : land::LandState::Closed;
    }

    template <typename Ground>
    void look_at_rights(const land::LandArea& area, const Ground& ground,
                        land::LandFacts& facts) const {
        using land::LandOption;
        add(facts, LandOption::ManageRights, facts.actions.contains(land::Action::Manage));
        if (!area.owner || !office_.books().people.speaks_for(asker_.person, *area.owner)) {
            return;
        }
        add(facts, LandOption::Give, true);
        add(facts, LandOption::Rename, area.is_city());
        add(facts, LandOption::LetGo,
            !office_.refusal_of(asker_, now_, &land::AreaCommands::let_go, area.id));
        add(facts, LandOption::Split, area.tiles.size() >= kSmallestToSplit);
        add(facts, LandOption::SetRoad,
            !office_.refusal_of(asker_, now_, &land::AreaCommands::set_road, area.id,
                                !area.is_road));
        add(facts, LandOption::Merge, std::ranges::any_of(ground.areas(), [&](const auto* other) {
                return other->owner == area.owner && other->id != area.id &&
                       !office_.refusal_of(asker_, now_, &land::AreaCommands::merge, area.id,
                                           other->id);
            }));
    }

    static void add(land::LandFacts& facts, land::LandOption option, bool is_possible) {
        if (is_possible) {
            facts.options.add(option);
        }
    }

    const Office& office_;
    land::Asker asker_;
    land::Time now_;
};

}  // namespace vw::server
