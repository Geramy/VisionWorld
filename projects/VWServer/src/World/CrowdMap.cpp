#include <VWServer/World/CrowdMap.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <cmath>
#include <iterator>

namespace vw::server {

CrowdMap::Cell CrowdMap::cell_of(const wire::WorldPosition& position) {
    constexpr auto kCellsPerSector = static_cast<std::int64_t>(kSectorSizeMetres / kCellMetres);
    const auto along = [](std::int32_t sector, float local) {
        return sector * kCellsPerSector + static_cast<std::int64_t>(std::floor(local / kCellMetres));
    };
    return {along(position.sector_x(), position.local().x()),
            along(position.sector_z(), position.local().z())};
}

void CrowdMap::put(const PlayerSession& session) {
    const auto& avatar = session.avatar();
    const Person person{session.player(), avatar.position(), avatar.scale()};
    const auto cell = cell_of(person.position);
    largest_scale_ = std::max(largest_scale_, person.scale);

    const auto known = cell_by_player_.find(person.player);
    if (known != cell_by_player_.end() && known->second == cell) {
        *std::ranges::find(cells_.at(cell), person.player, &Person::player) = person;
        return;
    }
    remove(session);
    cells_[cell].push_back(person);
    cell_by_player_.emplace(person.player, cell);
}

void CrowdMap::remove(const PlayerSession& session) {
    const auto known = cell_by_player_.find(session.player());
    if (known == cell_by_player_.end()) {
        return;
    }
    const auto cell = cells_.find(known->second);
    std::erase_if(cell->second,
                  [&](const Person& person) { return person.player == session.player(); });
    if (cell->second.empty()) {
        cells_.erase(cell);
    }
    cell_by_player_.erase(known);
}

std::vector<CrowdMap::Person> CrowdMap::near(const wire::WorldPosition& place,
                                             float metres) const {
    const auto [x, z] = cell_of(place);
    const auto rings = static_cast<std::int64_t>(std::ceil(metres / kCellMetres));
    std::vector<Person> found;
    for (auto column = x - rings; column <= x + rings; ++column) {
        for (auto cell = cells_.lower_bound({column, z - rings});
             cell != cells_.end() && cell->first <= Cell{column, z + rings}; ++cell) {
            std::ranges::copy_if(cell->second, std::back_inserter(found), [&](const auto& person) {
                const auto way = offset_between(place, person.position);
                return std::hypot(way.x(), way.z()) < metres;
            });
        }
    }
    return found;
}

}  // namespace vw::server
