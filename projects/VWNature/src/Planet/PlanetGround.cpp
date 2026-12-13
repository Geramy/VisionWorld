#include <VWNature/Planet/PlanetGround.hpp>

#include <VWNature/Planet/LocalMap.hpp>
#include <VWNature/Planet/PlanSurface.hpp>
#include <VWShared/Terrain/TerrainChunk.hpp>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <utility>

namespace vw::nature {
namespace {

using globe::PieceId;
static_assert(PieceId::kCells + 1 == TerrainChunk::kSamplesPerSide);
using globe::Vector;

/// How far the level of water reaches into its banks, in its own steps, so that the land
/// decides where the shore is.
constexpr auto kStepsIntoBanks = 1.5;

}  // namespace

PlanetGround::PlanetGround(std::span<const std::byte> plan_file, std::size_t max_areas, double worn_cell)
    : planet_(plan_file),
      channels_(planet_.plan(), planet_.surface().lakes()),
      keeper_(
          [this, worn_cell](std::uint32_t id, const std::atomic<bool>& should_stop) {
              return Catchment::make(planet_.plan(), channels_, planet_.surface(), id, worn_cell, should_stop);
          },
          max_areas) {}

const Catchment* PlanetGround::area_in(Areas& areas, std::uint32_t id) const {
    if (id == Channels::kNoArea) {
        return nullptr;
    }
    auto& area = areas[id];
    if (!area) {
        area = keeper_.get(id);
    }
    return area.get();
}

std::vector<float> PlanetGround::heights(const PieceId& piece) const {
    if (!is_worn(piece)) {
        return planet_.heights(piece);
    }
    constexpr auto kPoints = PieceId::kCells + 1;
    std::vector<float> found;
    found.reserve(std::size_t{kPoints} * kPoints);
    const auto cell_metres = piece.cell_metres();
    Areas areas;
    for (std::uint32_t row = 0; row < kPoints; ++row) {
        for (std::uint32_t column = 0; column < kPoints; ++column) {
            const auto direction = piece.direction_at(column, row);
            const auto spot = planet_.surface().spot(direction, cell_metres);
            const auto* area = area_in(areas, channels_.area_at(spot));
            found.push_back(static_cast<float>(area != nullptr ? area->height(direction, spot) : spot.ground));
        }
    }
    return found;
}

std::shared_ptr<const WaterSheet> PlanetGround::water(const PieceId& piece) const {
    if (!is_worn(piece)) {
        return nullptr;
    }
    constexpr auto kPoints = PieceId::kCells / kWaterStep + 1;
    const auto step = piece.cell_metres() * kWaterStep;
    // Of a narrower river the ground between two heights would show no bed.
    const auto narrowest = piece.level == PieceId::kFinest ? 0.0 : piece.cell_metres();
    std::vector<std::int32_t> levels;
    levels.reserve(std::size_t{kPoints} * kPoints);
    auto has_water = false;
    Areas areas;
    for (std::uint32_t row = 0; row < kPoints; ++row) {
        for (std::uint32_t column = 0; column < kPoints; ++column) {
            const auto direction = piece.direction_at(column * kWaterStep, row * kWaterStep);
            const auto spot = planet_.surface().spot(direction, piece.cell_metres());
            const auto* area = area_in(areas, channels_.area_at(spot));
            const auto level =
                area != nullptr ? area->water(direction, spot, kStepsIntoBanks * step, narrowest) : std::nullopt;
            has_water = has_water || level.has_value();
            levels.push_back(level ? static_cast<std::int32_t>(std::floor(*level * kStepsPerMetre + 0.5))
                                   : WaterSheet::kNone);
        }
    }
    return has_water ? std::make_shared<const WaterSheet>(kPoints, std::move(levels)) : nullptr;
}

bool PlanetGround::is_ready(const PieceId& piece, Need need) const {
    if (!is_worn(piece)) {
        return true;
    }
    // Narrow corners of other areas can lie between these; heights() waits for them.
    constexpr std::uint32_t kLook = 8;
    std::vector<std::uint32_t> ids;
    for (std::uint32_t row = 0; row <= PieceId::kCells; row += kLook) {
        for (std::uint32_t column = 0; column <= PieceId::kCells; column += kLook) {
            const auto direction = piece.direction_at(column, row);
            ids.push_back(channels_.area_at(planet_.surface().spot(direction, piece.cell_metres())));
        }
    }
    std::ranges::sort(ids);
    const auto again = std::ranges::unique(ids);
    ids.erase(again.begin(), again.end());
    auto is_ready = true;
    for (const auto id : ids) {
        // Asks for all that are missing, not only for the first.
        is_ready = (id == Channels::kNoArea || keeper_.find(id, need) != nullptr) && is_ready;
    }
    return is_ready;
}

std::optional<float> PlanetGround::known_height(const Vector& direction) const {
    const auto piece = PieceId::containing(direction, PieceId::kFinest);
    const auto place = piece.spot_of(direction);
    auto is_known = true;
    const auto height = TerrainChunk::height_between(
        static_cast<float>(place.column), static_cast<float>(place.row), [&](std::size_t column, std::size_t row) {
            const auto corner = piece.direction_at(static_cast<std::uint32_t>(column), static_cast<std::uint32_t>(row));
            const auto spot = planet_.surface().spot(corner, piece.cell_metres());
            const auto id = channels_.area_at(spot);
            const auto area = id == Channels::kNoArea ? nullptr : keeper_.find(id, Need::Now);
            is_known = is_known && (area || id == Channels::kNoArea);
            const auto metres = static_cast<float>(area ? area->height(corner, spot) : spot.ground);
            return static_cast<float>(std::lround(metres * 100.0F)) / 100.0F;
        });
    return is_known ? std::optional{height} : std::nullopt;
}

std::optional<double> PlanetGround::known_water(const Vector& direction) const {
    const auto spot = planet_.surface().spot(direction, 1.0);
    const auto id = channels_.area_at(spot);
    const auto area = id == Channels::kNoArea ? nullptr : keeper_.find(id, Need::Now);
    return area ? area->water(direction, spot, 0.0, 0.0) : std::nullopt;
}

void PlanetGround::prepare_around(const Vector& direction) const {
    constexpr auto kReach = 6'000.0;
    constexpr auto kLooks = 2;
    const LocalMap map{direction};
    for (auto z = -kLooks; z <= kLooks; ++z) {
        for (auto x = -kLooks; x <= kLooks; ++x) {
            const auto there = map.direction_at(x * kReach / kLooks, z * kReach / kLooks);
            const auto id = channels_.area_at(planet_.surface().spot(there, 1.0));
            if (id != Channels::kNoArea) {
                static_cast<void>(keeper_.find(id, x == 0 && z == 0 ? Need::Now : Need::Later));
            }
        }
    }
}

}  // namespace vw::nature
