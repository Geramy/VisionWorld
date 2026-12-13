#include <VWServer/World/CrowdMap.hpp>

#include <VWShared/Core/WaysFrom.hpp>

#include <algorithm>
#include <cmath>
#include <iterator>

namespace vw::server {

void CrowdMap::put(const PlayerSession& session) {
    const auto& avatar = session.avatar();
    const Person person{session.player(), avatar.position(), avatar.scale()};
    const auto cell = Cell::containing(person.position);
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
    const auto height = metres + kJumpMetres;
    const auto rings =
        static_cast<std::int64_t>(std::ceil(height / static_cast<float>(Cell::kSizeMetres)));
    const WaysFrom ways{place};
    std::vector<Person> found;
    for_each_around(
        Cell::containing(place), rings, cells_.end(),
        [&](const Cell& cell) { return cells_.lower_bound(cell); },
        [](const auto& cell) { return cell->first; },
        [&](const auto& cell) {
            std::ranges::copy_if(cell.second, std::back_inserter(found), [&](const auto& person) {
                const auto way = ways.to(person.position);
                return std::hypot(way.x(), way.z()) < metres && std::abs(way.y()) < height;
            });
        });
    return found;
}

}  // namespace vw::server
