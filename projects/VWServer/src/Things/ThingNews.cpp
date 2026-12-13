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

/// From the middle of a city to the furthest that lies in it.
constexpr auto kToCornerMetres = 725.0;

/// From a spot in the city to the nearest point of the square, over the ground.
float metres_to(const things::CityFrame::Spot& spot, const ThingSquare& square) {
    constexpr auto kSize = static_cast<double>(ThingSquare::kSizeMetres);
    const auto beyond = [](double from, std::int32_t index) {
        const auto inside = from - index * kSize;
        return std::max({-inside, inside - kSize, 0.0});
    };
    return static_cast<float>(std::hypot(beyond(spot.x, square.x), beyond(spot.z, square.z)));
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
                                                   float sight_metres, const land::LandMap& land) {
    std::vector<std::pair<float, ThingSquare>> found;
    for (const auto* site : land.sites().within(place, double{sight_metres} + kToCornerMetres)) {
        const auto spot = site->frame.spot_under(place);
        for (std::int32_t i = 0; i < ThingSquare::kPerCity; ++i) {
            const auto square = ThingSquare::from_index(site->place, i);
            if (const auto metres = metres_to(spot, square); metres <= sight_metres) {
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
           metres_between(*view.complete_at, place) < kStepMetres;
}

std::vector<ThingSquare> ThingNews::left_behind(ThingView& view, const wire::WorldPosition& place,
                                                const land::LandMap& land) const {
    std::vector<ThingSquare> left;
    const land::CitySite* site = nullptr;
    std::erase_if(view.squares, [&](const auto& entry) {
        const auto& [square, told] = entry;
        // They are in the order of their cities.
        if (site == nullptr || site->place != square.city) {
            site = land.sites().find(square.city);
        }
        const auto is_far = site == nullptr || metres_to(site->frame.spot_under(place), square) >
                                                   sight_metres_ + kMarginMetres;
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

void ThingNews::name_owners(News& news, const land::LandBooks& books) {
    for (const auto& thing : news.things) {
        if (news.owners.size() == packets::VWThingsPacket::kMostOwners) {
            return;
        }
        if (const auto* owner = books.people.people().find(thing.owner)) {
            news.owners.emplace(thing.owner, owner->name);
        }
    }
}

std::int64_t ThingNews::size_of(const News& news) {
    constexpr std::size_t kAround = 60;
    constexpr std::size_t kAroundName = 28;
    std::size_t names = 0;
    for (const auto& [person, name] : news.owners) {
        names += kAroundName + name.size();
    }
    return static_cast<std::int64_t>(kAround + names + news.things.size() * sizeof(wire::Thing) +
                                     news.gone.size() * sizeof(ThingId));
}

}  // namespace vw::server
