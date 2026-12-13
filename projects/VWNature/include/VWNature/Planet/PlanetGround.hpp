#pragma once

#include <VWNature/Land/Need.hpp>
#include <VWNature/Planet/Catchment.hpp>
#include <VWNature/Planet/Channels.hpp>
#include <VWNature/Planet/Planet.hpp>
#include <VWNature/Shape/AreaKeeper.hpp>
#include <VWShared/Globe/PieceId.hpp>
#include <VWShared/Globe/Vector.hpp>
#include <VWShared/Terrain/WaterSheet.hpp>

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <vector>

namespace vw::nature {

/// The ground of the planet as people walk on it: with the valleys, rivers and beaches that
/// running water made. That takes a second or two for some twenty kilometres of land, so it
/// is worked out on a thread of its own where somebody comes. Any thread may ask.
class PlanetGround {
public:
    /// One takes about 8 MB.
    static constexpr std::size_t kMaxAreas = 16;
    /// Larger cells show the ground of the plan alone. One piece of them would need many areas.
    static constexpr double kLargestWornCell = 70.0;
    /// Cells from one level of water to the next, and how fine levels are kept.
    static constexpr std::uint32_t kWaterStep = 4;
    static constexpr double kStepsPerMetre = 100.0;

    /// The bytes of a PlanFile. Throws std::runtime_error if they are none. `worn_cell` is for
    /// tests: water wears land in larger cells much sooner, but into other land.
    explicit PlanetGround(std::span<const std::byte> plan_file, std::size_t max_areas = kMaxAreas,
                          double worn_cell = Catchment::kCellMetres);

    [[nodiscard]] const Planet& planet() const { return planet_; }

    /// Metres above the sea of all corners of the cells of a piece, row after row. Waits
    /// when the land there was not worked out yet.
    [[nodiscard]] std::vector<float> heights(const globe::PieceId& piece) const;

    /// The levels of rivers in a piece, for every kWaterStep cells in steps of a centimetre.
    /// Null where there is none but the sea. Waits like heights().
    [[nodiscard]] std::shared_ptr<const WaterSheet> water(const globe::PieceId& piece) const;

    /// False when the land there has to be worked out first, which then begins. Never waits.
    [[nodiscard]] bool is_ready(const globe::PieceId& piece, Need need) const;

    /// The ground under a direction, as whoever has the finest piece there walks on it: heights
    /// in whole centimetres with two flat triangles between four of them; see
    /// TerrainChunk::height_between. Empty where the land was not worked out yet. Has it
    /// worked out then.
    [[nodiscard]] std::optional<float> known_height(const globe::Vector& direction) const;
    /// The surface of a river or lake there, empty where there is none. Also empty as long as
    /// known_height() is. The sea lies at 0.
    [[nodiscard]] std::optional<double> known_water(const globe::Vector& direction) const;

    /// Has all land worked out that somebody there could soon come to.
    void prepare_around(const globe::Vector& direction) const;

    /// Waits until all that anyone asked for is worked out. For tests.
    void finish() const { keeper_.finish(); }

private:
    using Areas = std::map<std::uint32_t, std::shared_ptr<const Catchment>>;

    [[nodiscard]] static bool is_worn(const globe::PieceId& piece) { return piece.cell_metres() <= kLargestWornCell; }
    /// The area of a place, waiting for it when it is not among `areas`. Null in the open sea.
    [[nodiscard]] const Catchment* area_in(Areas& areas, std::uint32_t id) const;

    Planet planet_;
    Channels channels_;
    /// Last, as its thread uses all of the above.
    mutable AreaKeeper<std::uint32_t, Catchment> keeper_;
};

}  // namespace vw::nature
