#pragma once

#include <VWLand/Areas/CitySite.hpp>
#include <VWLand/Core/KeyHash.hpp>
#include <VWShared/Core/SpaceCell.hpp>

#include <unordered_map>
#include <vector>

namespace vw::land {

/// Finds cities by where they are. It cuts space into cubes and knows for each one which
/// cities reach into it, so no place on the planet is special and asking takes the same
/// short time however many there are.
class CityIndex {
public:
    /// The city under or above a place. Null on free land.
    [[nodiscard]] const CitySite* at(const wire::WorldPosition& position) const;
    /// The city that lies exactly there.
    [[nodiscard]] const CitySite* find(const CityPlace& place) const {
        const auto found = sites_.find(place);
        return found == sites_.end() ? nullptr : &found->second;
    }
    /// All whose middles are at most so many metres from the ground there, nearest first.
    [[nodiscard]] std::vector<const CitySite*> within(const wire::WorldPosition& position,
                                                      double metres) const;

    /// Pointers to a site stay good until it is removed.
    CitySite& put(const CityPlace& place);
    void remove(const CityPlace& place);

private:
    using Cube = SpaceCell<2'048>;

    /// Calls `visit` with each cube that a ball of space touches.
    template <typename Visit>
    static void for_each_cube(const globe::Place& middle, double metres, Visit&& visit) {
        const globe::Vector far{metres, metres, metres};
        const auto low = Cube::containing(globe::Place::at(middle.from_centre() - far));
        const auto high = Cube::containing(globe::Place::at(middle.from_centre() + far));
        for (auto z = low.z; z <= high.z; ++z) {
            for (auto y = low.y; y <= high.y; ++y) {
                for (auto x = low.x; x <= high.x; ++x) {
                    visit(Cube{z, y, x});
                }
            }
        }
    }

    std::unordered_map<CityPlace, CitySite, KeyHash> sites_;
    std::unordered_map<Cube, std::vector<const CitySite*>, KeyHash> cubes_;
};

}  // namespace vw::land
