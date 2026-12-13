#include <VWClientCore/Options/LandOptions.hpp>

#include <VWClientCore/Options/VisitorsOption.hpp>
#include <VWClientCore/Ownership/Neighbours.hpp>
#include <VWClientCore/Ownership/ParcelCuts.hpp>
#include <VWClientCore/Ownership/PlanTiles.hpp>

#include <array>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace vw::client {
namespace {

bool may(const Target& target, land::LandOption option) {
    return target.land && target.land->facts.options.contains(option);
}

std::vector<ParcelCuts::Cut> cuts(const Target& target) {
    const auto& city = target.land->city;
    return city ? ParcelCuts::around(*city, target.land->facts.tile)
                : std::vector<ParcelCuts::Cut>{};
}

std::vector<Neighbours::One> neighbours(const Target& target) {
    const auto& [facts, city] = *target.land;
    return city && facts.area ? Neighbours::to_join(*city, *facts.area)
                              : std::vector<Neighbours::One>{};
}

struct Way {
    const char* name;
    const char* symbol;
};

/// In the order of Neighbours::Side.
constexpr std::array<Way, 4> kWays{{{"To the north", "arrow.up"},
                                    {"To the east", "arrow.right"},
                                    {"To the south", "arrow.down"},
                                    {"To the west", "arrow.left"}}};

Option road_option(std::string name, bool is_road,
                   const std::function<void(const land::LandRequest&)>& request) {
    return {.id = is_road ? "end-road" : "make-road",
            .name = std::move(name),
            .symbol = is_road ? "road.lanes.curved.right" : "road.lanes",
            .place = OptionPlace::Owner,
            .applies =
                [is_road](const Target& target) {
                    return may(target, land::LandOption::SetRoad) && target.land->facts.area &&
                           (target.land->facts.state == land::LandState::Road) == is_road;
                },
            .act =
                [is_road, request](const Target& target) {
                    request(land::SetRoad{.area = *target.land->facts.area, .is_road = !is_road});
                }};
}

Option split_option(const std::function<void(const land::LandRequest&)>& request) {
    return {.id = "split",
            .name = "Split off a piece",
            .symbol = "square.split.2x2.fill",
            .place = OptionPlace::Owner,
            .applies =
                [](const Target& target) {
                    return may(target, land::LandOption::Split) && !cuts(target).empty();
                },
            .steps =
                [request](const Target& target) {
                    std::vector<Option> steps;
                    for (const auto& cut : cuts(target)) {
                        const auto metres = std::to_string(cut.metres);
                        steps.push_back({.id = "split-" + metres,
                                         .name = metres + " x " + metres + " m",
                                         .symbol = "square.dashed",
                                         .square_metres_wide = cut.metres,
                                         .act = [request, piece = cut.piece](const Target& chosen) {
                                             request(land::SplitArea{
                                                 .area = *chosen.land->facts.area, .piece = piece});
                                         },
                                         .piece = cut.piece});
                    }
                    return steps;
                }};
}

Option join_option(const std::function<void(const land::LandRequest&)>& request) {
    return {.id = "join",
            .name = "Join with land beside it",
            .symbol = "square.fill.on.square.fill",
            .place = OptionPlace::Owner,
            .applies =
                [](const Target& target) {
                    return may(target, land::LandOption::Merge) && !neighbours(target).empty();
                },
            .steps =
                [request](const Target& target) {
                    std::vector<Option> steps;
                    for (const auto& next : neighbours(target)) {
                        const auto& way = kWays[static_cast<std::size_t>(next.side)];
                        steps.push_back({.id = "join-" + std::to_string(static_cast<std::uint64_t>(next.area)),
                                         .name = way.name,
                                         .symbol = way.symbol,
                                         .act = [request, other = next.area](const Target& chosen) {
                                             request(land::MergeAreas{
                                                 .area = *chosen.land->facts.area, .other = other});
                                         },
                                         .piece = PlanTiles::of(*target.land->city, next.area)});
                    }
                    return steps;
                }};
}

Option rename_option(const std::function<void(const land::LandRequest&)>& ask_for_name) {
    return {.id = "rename",
            .name = "Rename the city",
            .symbol = "pencil",
            .place = OptionPlace::Owner,
            .applies =
                [](const Target& target) {
                    return may(target, land::LandOption::Rename) && target.land->facts.area;
                },
            .act =
                [ask_for_name](const Target& target) {
                    ask_for_name(land::RenameCity{.area = *target.land->facts.area, .name = {}});
                }};
}

/// The server does this when it is asked a second time, and says after the first what is lost.
Option let_go_option(const std::function<void(const land::LandRequest&)>& request) {
    const auto let_go = [request](const Target& target) {
        request(land::LetGo{*target.land->facts.area});
    };
    return {.id = "let-go",
            .name = "Let this land go",
            .symbol = "hand.wave.fill",
            .place = OptionPlace::Owner,
            .applies =
                [](const Target& target) {
                    return may(target, land::LandOption::LetGo) && target.land->facts.area;
                },
            .act = let_go,
            .steps =
                [let_go](const Target&) {
                    return std::vector<Option>{{.id = "keep",
                                                .name = "Keep it",
                                                .symbol = "arrow.uturn.backward",
                                                .act = [](const Target&) {}},
                                               {.id = "let-go-for-good",
                                                .name = "Let it go for good",
                                                .symbol = "hand.wave.fill",
                                                .act = let_go}};
                },
            .note = "You will lose this land for good."};
}

}  // namespace

void LandOptions::add(OptionList& options, const Actions& actions) {
    for (const auto ability : {Ability::Ground, Ability::Map}) {
        options.add(ability,
                    {.id = "claim",
                     .name = "Claim this land",
                     .symbol = "flag.fill",
                     .applies = [](const Target& target) { return may(target, land::LandOption::Claim); },
                     .act =
                         [ask = actions.ask_for_name](const Target& target) {
                             ask(land::ClaimCity{.place = target.land->facts.city, .name = {}});
                         }});
        options.add(ability, split_option(actions.request));
        options.add(ability, join_option(actions.request));
        options.add(ability, road_option("Make it a road", false, actions.request));
        options.add(ability, road_option("End the road", true, actions.request));
        options.add(ability, VisitorsOption::make(actions.rights, actions.open_rights));
        options.add(ability, rename_option(actions.ask_for_name));
        options.add(ability, GiveOption::make(actions.heirs, actions.request));
        options.add(ability, let_go_option(actions.request));
    }
}

}  // namespace vw::client
