#pragma once

#include "SmallPlan.hpp"

#include <VWNature/Planet/LandMaker.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <cstddef>
#include <functional>
#include <memory>
#include <stdexcept>

namespace vw::nature {

/// Land with hills, rivers and a sea for tests that need more than a smooth ball.
struct SmallPlanet {
    /// Made anew, so nothing of it is worked out yet. An area takes about a tenth of a second.
    [[nodiscard]] static LandMaker land() {
        const auto plan = PlanFile::write(SmallPlan::make(kRings));
        return LandMaker{std::make_shared<const PlanetGround>(plan, PlanetGround::kMaxAreas, 256.0)};
    }

    /// In a lake. Waits until the land there is worked out.
    [[nodiscard]] static wire::WorldPosition place_in_lake(const LandMaker& land) {
        const auto plan = SmallPlan::make(kRings);
        for (std::uint32_t cell = 0; cell < plan.rings.cells(); ++cell) {
            if (plan.lake[cell] > 0.0F) {
                const auto place = position_of(globe::Place::above(plan.rings.direction_of(cell), 0.0));
                land.wait_for(place);
                if (land.known_water_at(place)) {
                    return place;
                }
            }
        }
        throw std::runtime_error("There is no lake");
    }

    /// A place whose ground is about as high as wanted, where the whole planet is looked over
    /// in steps of about a kilometre.
    [[nodiscard]] static wire::WorldPosition place_where(
        const LandMaker& land, const std::function<bool(float metres)>& is_wanted,
        const std::function<bool(const wire::WorldPosition&)>& is_right_there = {}) {
        constexpr std::uint8_t kCoarse = 4;
        for (std::uint32_t column = 0; column < 1U << kCoarse; ++column) {
            const globe::PieceId piece{.patch = 0, .level = kCoarse, .column = column, .row = 5};
            const auto tile = land.tile(piece);
            for (std::uint32_t row = 0; row < globe::PieceId::kCells; row += 4) {
                for (std::uint32_t cell = 0; cell < globe::PieceId::kCells; cell += 4) {
                    const auto place = position_of(globe::Place::above(piece.direction_at(cell, row), 0.0));
                    if (is_wanted(tile.sample(cell, row)) &&
                        (!is_right_there || is_right_there(place))) {
                        return place;
                    }
                }
            }
        }
        throw std::runtime_error("There is no such place");
    }

private:
    static constexpr std::uint32_t kRings = 256;
};

}  // namespace vw::nature
