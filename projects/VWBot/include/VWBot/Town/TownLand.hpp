#pragma once

#include <VWBot/Story/Storyteller.hpp>
#include <VWBot/Town/TownPlan.hpp>
#include <VWShared/Land/LandRequest.hpp>
#include <VWShared/Land/Refusal.hpp>
#include <VWShared/Land/Tile.hpp>
#include <VWShared/Land/TileSet.hpp>

#include <algorithm>
#include <chrono>
#include <optional>
#include <string>

namespace vw::bot {

/// The land that the builder of the town owns: the ground of the town and nothing else. Nobody can
/// claim less than a city, so the builder claims one, makes the town's ground a parcel, and gives up the
/// rest at once, which is free for others then. What was interrupted goes on where it stopped.
template <typename Transport>
class TownLand {
public:
    using Client = client::WorldClient<Transport>;

    TownLand(Storyteller<Transport>& story, Client& builder, const land::CityPlace& city)
        : story_(story), builder_(builder), city_(city) {}

    /// Returns whether the town may be built now.
    bool take() {
        if (!parcel() && !rest()) {
            story_.ask(builder_, land::LandRequest{land::ClaimCity{city_, kName}}, "Claiming the city");
            story_.expect("the city is the builder's", [&] { return rest().has_value(); });
        }
        if (const auto whole = rest(); whole && !parcel()) {
            story_.ask(builder_, land::LandRequest{land::SplitArea{*whole, ground()}}, "Parting the town from its city");
            story_.expect("the town has land of its own", [&] { return parcel().has_value(); });
        }
        if (parcel()) {
            give_up_rest();
        }
        return parcel().has_value();
    }

    /// Nothing is the builder's afterwards.
    void leave() {
        give_up_rest();
        if (const auto own = parcel()) {
            let_go(*own, "Letting the town's land go");
            story_.expect("the town's land is free", [&] { return !parcel(); });
        }
    }

    [[nodiscard]] bool is_held() const { return parcel() || rest(); }

private:
    static constexpr const char* kName = "Lantern Shore";
    /// The server wants to hear it twice, with some time between.
    static constexpr std::chrono::milliseconds kSecondThoughts{5'000};

    [[nodiscard]] static land::TileSet ground() {
        constexpr auto kField = TownPlan::kGround;
        const auto tile = [](float metres) { return static_cast<std::int32_t>(metres) / land::Tile::kSizeMetres; };
        return land::TileSet::rectangle({.x = tile(kField.low_x), .z = tile(kField.low_z)}, tile(kField.high_x - kField.low_x),
                                        tile(kField.high_z - kField.low_z));
    }

    /// What is left of the city, or all of it.
    [[nodiscard]] std::optional<AreaId> rest() const {
        return own([](const land::OwnArea& area) { return area.area == area.city; });
    }
    [[nodiscard]] std::optional<AreaId> parcel() const {
        return own([](const land::OwnArea& area) { return area.area != area.city; });
    }

    template <typename Wanted>
    [[nodiscard]] std::optional<AreaId> own(const Wanted& wanted) const {
        const auto& areas = *builder_.known_land().own_land();
        const auto found = std::ranges::find_if(
            areas, [&](const land::OwnArea& area) { return area.place == city_ && !area.group && wanted(area); });
        return found == areas.end() ? std::nullopt : std::optional{found->area};
    }

    void give_up_rest() {
        if (const auto whole = rest()) {
            let_go(*whole, "Leaving the rest of the city to others");
            story_.expect("the rest of the city is free", [&] { return !rest(); });
        }
    }

    void let_go(AreaId area, const std::string& what) {
        const auto first = story_.answer_to(builder_, land::LandRequest{land::LetGo{area}}, what);
        if (first && first->refusal() == land::Refusal::AskedOnce) {
            story_.pause(kSecondThoughts);
            story_.ask(builder_, land::LandRequest{land::LetGo{area}}, what);
        } else if (first && first->refusal()) {
            story_.complain(what + " was refused for reason " + std::to_string(static_cast<int>(*first->refusal())));
        }
    }

    Storyteller<Transport>& story_;
    Client& builder_;
    land::CityPlace city_;
};

}  // namespace vw::bot
