#include <VWServer/Ownership/BorderGuard.hpp>

#include <VWShared/Land/Tile.hpp>

#include <array>

namespace vw::server {
namespace {

constexpr std::array kActions{land::Action::Enter,     land::Action::Build,
                              land::Action::Terraform, land::Action::MoveObjects,
                              land::Action::Copy,      land::Action::Transfer,
                              land::Action::Manage};

wire::WorldPosition middle_of_tile(const wire::WorldPosition& place) {
    const auto tile = land::Tile::containing(place);
    const auto middle = [](std::int32_t index) {
        return (static_cast<float>(index) + 0.5F) * float{land::Tile::kSizeMetres};
    };
    return {place.sector_x(), place.sector_z(), wire::Vec3{middle(tile.x), 0.0F, middle(tile.z)}};
}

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
    const auto start = middle_of_tile(from);
    for (std::int32_t ring = 1; ring <= land::Tile::kPerSide; ++ring) {
        const auto metres = static_cast<float>(ring * land::Tile::kSizeMetres);
        for (const auto x : {0.0F, -1.0F, 1.0F}) {
            for (const auto z : {0.0F, -1.0F, 1.0F}) {
                const auto place = moved_by(start, {x * metres, 0.0F, z * metres});
                if ((x != 0.0F || z != 0.0F) && is_valid(place) && !closed_at(place, 0.0F)) {
                    return place;
                }
            }
        }
    }
    return std::nullopt;
}

}  // namespace vw::server
