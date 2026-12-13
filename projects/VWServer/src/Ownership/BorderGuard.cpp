#include <VWServer/Ownership/BorderGuard.hpp>

#include <VWShared/Things/CityFrame.hpp>

#include <array>
#include <cmath>

namespace vw::server {
namespace {

constexpr std::array kActions{land::Action::Enter,     land::Action::Build,
                              land::Action::Terraform, land::Action::MoveObjects,
                              land::Action::Copy,      land::Action::Transfer,
                              land::Action::Manage};

}  // namespace

std::optional<AreaId> BorderGuard::closed_at(const wire::WorldPosition& place,
                                             float above_ground_metres) const {
    const auto answer = permissions_.explain({.person = person_,
                                              .action = land::Action::Enter,
                                              .where = place,
                                              .above_ground_metres = above_ground_metres,
                                              .now = now_});
    return answer ? std::nullopt : answer.area;
}

land::ActionSet BorderGuard::rights_on(const land::LandArea& area) const {
    land::ActionSet rights;
    for (const auto action : kActions) {
        if (permissions_.explain_on(area, person_, action, now_)) {
            rights = rights | land::ActionSet{action};
        }
    }
    return rights;
}

std::optional<wire::WorldPosition> BorderGuard::way_out(const wire::WorldPosition& from) const {
    constexpr auto kTile = static_cast<float>(land::Tile::kSizeMetres);
    const auto* site = permissions_.land().sites().at(from);
    const things::CityFrame frame{site == nullptr ? land::CityPlace::facing_north(from) : site->place};
    const auto [x, z] = frame.spot_under(from);
    const auto middle = [](double metres) {
        return (std::floor(static_cast<float>(metres) / kTile) + 0.5F) * kTile;
    };
    for (std::int32_t ring = 1; ring <= land::Tile::kPerSide; ++ring) {
        const auto metres = static_cast<float>(ring) * kTile;
        for (const auto across : {0.0F, -1.0F, 1.0F}) {
            for (const auto along : {0.0F, -1.0F, 1.0F}) {
                const auto place =
                    frame.on_ground(middle(x) + across * metres, middle(z) + along * metres);
                if ((across != 0.0F || along != 0.0F) && !closed_at(place, 0.0F)) {
                    return place;
                }
            }
        }
    }
    return std::nullopt;
}

}  // namespace vw::server
