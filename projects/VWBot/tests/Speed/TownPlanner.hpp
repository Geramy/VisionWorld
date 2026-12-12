#pragma once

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
    explicit TownPlanner(Store& store) : store_(store) {}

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
    land::IdSource ids_{kServer};
    std::vector<PersonId> people_;
    std::size_t owner_count_ = 0;
    std::size_t area_count_ = 0;
};

}  // namespace vw::bot
