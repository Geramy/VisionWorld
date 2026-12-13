#include <VWServer/Things/ThingNews.hpp>

#include <VWLand/Office/ModelUse.hpp>
#include <VWSchemas/common/Thing_generated.h>
#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <cmath>
#include <set>

namespace vw::server {
namespace {

using things::ThingSquare;

/// From the place to the nearest point of the square, over the ground.
float metres_to(const wire::WorldPosition& place, const ThingSquare& square) {
    constexpr auto kSize = static_cast<float>(ThingSquare::kSizeMetres);
    const wire::WorldPosition corner{square.city.x, square.city.z,
                                     wire::Vec3{static_cast<float>(square.x) * kSize, 0.0F,
                                                static_cast<float>(square.z) * kSize}};
    const auto to_corner = offset_between(place, corner);
    const auto beyond = [](float from) { return std::max({from, -from - kSize, 0.0F}); };
    return std::hypot(beyond(to_corner.x()), beyond(to_corner.z()));
}

/// Those whose things were hidden, or are shown again.
std::set<PersonId> hidden_or_shown(const land::LandChanges& changes) {
    std::set<PersonId> people;
    for (const auto& event : changes.log) {
        if (event.deed == land::Deed::ThingsHidden || event.deed == land::Deed::ThingsShown) {
            people.insert(PersonId{event.about});
        }
    }
    return people;
}

}  // namespace

std::vector<ThingSquare> ThingNews::squares_around(const wire::WorldPosition& place,
                                                   float sight_metres) {
    constexpr auto kSize = static_cast<float>(ThingSquare::kSizeMetres);
    const auto reach = static_cast<int>(std::ceil(sight_metres / kSize));
    std::vector<std::pair<float, ThingSquare>> found;
    for (int z = -reach; z <= reach; ++z) {
        for (int x = -reach; x <= reach; ++x) {
            const auto there = moved_by(place, wire::Vec3{static_cast<float>(x) * kSize, 0.0F,
                                                          static_cast<float>(z) * kSize});
            const ThingSquare square{.city = land::CityPlace::containing(there),
                                     .x = static_cast<std::int32_t>(there.local().x() / kSize),
                                     .z = static_cast<std::int32_t>(there.local().z() / kSize)};
            if (const auto metres = metres_to(place, square); metres <= sight_metres) {
                found.emplace_back(metres, square);
            }
        }
    }
    std::ranges::sort(found);
    std::vector<ThingSquare> squares;
    squares.reserve(found.size());
    for (const auto& [metres, square] : found) {
        squares.push_back(square);
    }
    return squares;
}

void ThingNews::note(const land::LandChanges& changes, const land::LandBooks& books) {
    for (const auto& block : changes.people.blocks.put) {
        new_eyes_[block.who.by] = ++edition_;
    }
    for (const auto& block : changes.people.blocks.gone) {
        new_eyes_[block.by] = ++edition_;
    }
    const auto people = hidden_or_shown(changes);
    if (changes.things.empty() && people.empty()) {
        return;
    }
    ++edition_;
    const auto remember = [&](const land::PlacedThing& placed) {
        auto& square = changes_[ThingSquare::containing(placed.place, placed.thing.pose.place)];
        if (square.empty() || square.back().edition != edition_ ||
            square.back().thing != placed.key()) {
            square.push_back({.edition = edition_, .thing = placed.key()});
        }
        if (square.size() > 2 * kMostRemembered) {
            square.erase(square.begin(), square.end() - std::ptrdiff_t{kMostRemembered});
        }
    };
    std::ranges::for_each(changes.things_before, remember);
    std::ranges::for_each(changes.things.put, remember);
    if (!people.empty()) {
        books.things.things().for_each([&](const land::PlacedThing& placed) {
            const auto& look = placed.thing.form.model;
            const auto* model = look ? books.models.find(look->file) : nullptr;
            if (people.contains(placed.thing.owner) ||
                (model != nullptr && people.contains(model->importer))) {
                remember(placed);
            }
        });
    }
}

void ThingNews::start_over() {
    start_ = ++edition_;
    changes_.clear();
}

bool ThingNews::knows_all(const ThingView& view, const wire::WorldPosition& place) const {
    return view.complete_at && view.complete_edition == edition_ &&
           length(offset_between(*view.complete_at, place)) < kStepMetres;
}

std::vector<ThingSquare> ThingNews::left_behind(ThingView& view,
                                                const wire::WorldPosition& place) const {
    std::vector<ThingSquare> left;
    std::erase_if(view.squares, [&](const auto& entry) {
        const auto& [square, told] = entry;
        const auto is_far = metres_to(place, square) > sight_metres_ + kMarginMetres;
        if (is_far && told.has_things) {
            left.push_back(square);
        }
        return is_far;
    });
    return left;
}

std::uint64_t ThingNews::edition_of(const ThingSquare& square) const {
    const auto found = changes_.find(square);
    return found == changes_.end() ? start_ : found->second.back().edition;
}

std::vector<ThingNews::News> ThingNews::news_of(const ThingSquare& square, ThingView::Told& told,
                                                PersonId viewer,
                                                const land::LandBooks& books) const {
    constexpr auto kMost = packets::VWThingsPacket::kMostThings;
    const land::ModelUse looks{books};
    const auto found = changes_.find(square);
    const auto is_whole = told.edition < start_ || found == changes_.end() ||
                          (found->second.size() >= kMostRemembered &&
                           found->second.front().edition > told.edition);
    if (!is_whole) {
        News news{.square = square};
        std::set<ThingId> seen;
        for (const auto& [edition, id] : found->second) {
            if (edition <= told.edition || !seen.insert(id).second) {
                continue;
            }
            const auto* placed = books.things.things().find(id);
            if (placed != nullptr && books.shows(*placed) &&
                ThingSquare::containing(placed->place, placed->thing.pose.place) == square) {
                news.things.push_back(looks.seen_by(viewer, *placed));
                told.has_things = true;
            } else {
                news.gone.push_back(id);
            }
        }
        if (news.things.size() + news.gone.size() <= kMost) {
            return {std::move(news)};
        }
    }
    const auto things = things_in(square, viewer, books);
    const auto had_things = std::exchange(told.has_things, !things.empty());
    if (things.empty() && !had_things) {
        return {};
    }
    std::vector<News> parts;
    for (std::size_t first = 0; first == 0 || first < things.size(); first += kMost) {
        const auto last = std::min(first + kMost, things.size());
        parts.push_back({.square = square,
                         .starts_over = first == 0,
                         .things = {things.begin() + static_cast<std::ptrdiff_t>(first),
                                    things.begin() + static_cast<std::ptrdiff_t>(last)}});
    }
    return parts;
}

std::vector<things::Thing> ThingNews::things_in(const ThingSquare& square, PersonId viewer,
                                                const land::LandBooks& books) {
    constexpr auto kCells = land::ThingCell::kPerSide / ThingSquare::kPerSide;
    const land::ModelUse looks{books};
    std::vector<things::Thing> things;
    const auto* ground = books.land.ground_at(square.city);
    if (ground == nullptr) {
        return things;
    }
    const auto city = ground->areas().front()->city;
    if (books.things.cells_of(city).empty()) {
        return things;
    }
    for (std::int32_t z = 0; z < kCells; ++z) {
        for (std::int32_t x = 0; x < kCells; ++x) {
            const auto& cell = books.things.cell_at(
                city, {.x = square.x * kCells + x, .z = square.z * kCells + z});
            for (const auto id : cell.things) {
                const auto& placed = *books.things.things().find(id);
                if (books.shows(placed)) {
                    things.push_back(looks.seen_by(viewer, placed));
                }
            }
        }
    }
    return things;
}

std::int64_t ThingNews::size_of(const News& news) {
    constexpr std::size_t kAround = 60;
    return static_cast<std::int64_t>(kAround + news.things.size() * sizeof(wire::Thing) +
                                     news.gone.size() * sizeof(ThingId));
}

}  // namespace vw::server
