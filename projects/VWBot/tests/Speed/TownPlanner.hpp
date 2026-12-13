#pragma once

#include "SpeedTowns.hpp"

#include <VWLand/Office/LandOffice.hpp>
#include <VWLand/Storage/DirectJournal.hpp>

#include <cstdint>
#include <stdexcept>
#include <vector>

namespace vw::bot {

/// Fills a store with people and their cities, before a world opens on it.
template <typename Store>
class TownPlanner {
public:
    /// `around` is where furnish() puts things, with the start in the middle of its first city.
    explicit TownPlanner(Store& store, const land::CityGrid& around = SpeedTowns::kNear)
        : store_(store), around_(around) {}

    /// The people with the keys 1 to `count`, who then own all that comes.
    void settle(std::uint8_t count) {
        land::DirectJournal journal{store_, kServer};
        const auto stored = load();
        land::LandOffice office{journal, stored, kServer};
        for (std::uint8_t number = 1; number <= count; ++number) {
            const PersonKey key{{number}};
            static_cast<void>(office.operate(land::Time{}, &land::OperatorCommands::admit,
                                             land::Arrival{key, key.bytes, "Bot"}));
            static_cast<void>(office.settle());
            people_.push_back(*office.person_with(key));
        }
        ids_.continue_after(load().last_id);
    }

    /// A city cut into squares with sides of `tiles`, each with the next owner. Every tenth
    /// has a long list of rights.
    void build(const land::CityPlace& place, std::int32_t tiles) {
        const auto city = ids_.take<AreaId>();
        land::LandChanges changes;
        changes.land.cities.put.push_back(
            {.id = city, .place = place, .name = "City", .founder = next_owner(), .limits = {}});
        for (std::int32_t z = 0; z < land::Tile::kPerSide; z += tiles) {
            for (std::int32_t x = 0; x < land::Tile::kPerSide; x += tiles) {
                const auto area = x + z == 0 ? city : ids_.take<AreaId>();
                changes.land.areas.put.push_back(
                    {.id = area,
                     .city = city,
                     .place = place,
                     .owner = next_owner(),
                     .tiles = land::TileSet::rectangle({x, z}, tiles, tiles),
                     .offer = {}});
                if (++area_count_ % 10 == 0) {
                    changes.access.put.push_back(long_list(area));
                }
            }
        }
        changes.last_id = ids_.last();
        if (store_.save(changes) != land::Saving::Saved) {
            throw std::runtime_error{"Cannot store a city"};
        }
    }

    /// Puts boxes on the land around the start, as many to a square of 32 m as there may be,
    /// each owned by who owns the land. A city has room for 102,400.
    void furnish(std::uint32_t count) {
        constexpr std::uint32_t kInSquare = 100;
        constexpr std::uint32_t kMostSquares = land::Tile::kPerSide / 2;
        auto squares = std::uint32_t{1};
        while (squares * squares * kInSquare < count) {
            ++squares;
        }
        if (squares > kMostSquares) {
            throw std::runtime_error{"So many things do not fit into a city"};
        }
        const auto first = static_cast<std::int32_t>((kMostSquares - squares) / 2 * 2);
        const auto stored = load();
        land::LandMap map;
        map.apply(stored.land);
        for (std::uint32_t done = 0; done < count;) {
            const auto square = done / kInSquare;
            const land::Tile tile{.x = first + static_cast<std::int32_t>(square % squares * 2),
                                  .z = first + static_cast<std::int32_t>(square / squares * 2)};
            land::LandChanges changes;
            for (std::uint32_t i = 0; i < kInSquare && done < count; ++i, ++done) {
                // In the ground, as nothing is too high there wherever it is.
                constexpr float kHeight = 1.0F;
                const auto x = static_cast<float>(tile.x * 16 + 1) +
                               static_cast<float>(i % 10) * 3.0F;
                const auto z = static_cast<float>(tile.z * 16 + 1) +
                               static_cast<float>(i / 10) * 3.0F;
                const auto* area = map.area_at(around_.place(0, 0, {x, 0.0F, z}));
                changes.things.put.push_back(
                    {.thing = {.id = ids_.take<ThingId>(),
                               .pose = {.place = things::ThingPlace::at({x, kHeight, z})},
                               .owner = std::get<PersonId>(*area->owner)},
                     .city = area->city,
                     .place = area->place});
            }
            changes.last_id = ids_.last();
            if (store_.save(changes) != land::Saving::Saved) {
                throw std::runtime_error{"Cannot store things"};
            }
        }
    }

    [[nodiscard]] std::size_t area_count() const { return area_count_; }

private:
    /// Not the one of the world.
    static constexpr std::uint16_t kServer = 2;

    [[nodiscard]] land::LandChanges load() {
        auto stored = store_.load(kServer);
        if (!stored) {
            throw std::runtime_error{"Cannot load the store"};
        }
        return std::move(*stored);
    }

    [[nodiscard]] PersonId next_owner() { return people_[++owner_count_ % people_.size()]; }

    [[nodiscard]] land::AccessList long_list(AreaId area) const {
        auto list = land::AccessList::open_to_visitors(area);
        for (const auto person : people_) {
            list.grants.emplace(person, land::Grant{{land::Action::Build}, {}});
        }
        return list;
    }

    Store& store_;
    land::CityGrid around_;
    land::IdSource ids_{kServer};
    std::vector<PersonId> people_;
    std::size_t owner_count_ = 0;
    std::size_t area_count_ = 0;
};

}  // namespace vw::bot
