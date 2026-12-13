#include <VWNature/Land/LandGenerator.hpp>

#include <VWNature/Shape/AreaLibrary.hpp>
#include <VWNature/Shape/LandSquare.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace vw::nature {
namespace {

constexpr auto kLastSample = static_cast<double>(TerrainChunk::kSamplesPerSide - 1);

/// Further than anyone comes while an area is worked out, unless they jump.
constexpr auto kNearby = 1'500.0;

/// Areas count heights from the sea, chunks from the start.
constexpr auto kStartAboveSea = -double{kSeaLevelMetres};

constexpr auto kWaterStep = static_cast<double>(TerrainChunk::kWaterStepMetres);

/// How far levels reach into the banks, in steps between them. Every cell that the shore
/// goes through needs four of them.
constexpr auto kStepsIntoBanks = 1.8;

std::int32_t stepped(double metres_above_sea, double steps_per_metre) {
    return static_cast<std::int32_t>(
        std::lround((metres_above_sea - kStartAboveSea) * steps_per_metre));
}

std::int32_t stepped(const std::optional<double>& metres_above_sea, double steps_per_metre) {
    return metres_above_sea ? stepped(*metres_above_sea, steps_per_metre) : WaterSheet::kNone;
}

double metres_from_origin(std::int32_t sector, float local) {
    return static_cast<double>(sector) * kSectorSizeMetres + static_cast<double>(local);
}

}  // namespace

LandGenerator::LandGenerator(std::uint64_t seed, const wire::WorldPosition& start)
    : library_(std::make_shared<AreaLibrary>(seed)),
      start_x_(metres_from_origin(start.sector_x(), start.local().x())),
      start_z_(metres_from_origin(start.sector_z(), start.local().z())) {}

TerrainChunk LandGenerator::generate(const TerrainChunkId& id) const {
    auto [heights, water] = sample(square_at(id.corner(), 1.0), 100.0);
    return {id, kFirstVersion, std::move(heights), std::move(water)};
}

OverviewTile LandGenerator::generate(const OverviewTileId& id) const {
    auto [heights, water] = sample(square_at(id.corner(), static_cast<double>(id.step_metres())),
                                   1.0 / static_cast<double>(OverviewTile::height_unit(id.level)));
    return {id, kFirstVersion, std::move(heights), std::move(water)};
}

float LandGenerator::ground_at(const TerrainChunkId& id, float x, float z) const {
    auto known = known_ground_at(id, x, z);
    while (!known) {
        wait_for(moved_by(id.corner(), {x, 0.0F, z}));
        known = known_ground_at(id, x, z);
    }
    return *known;
}

std::optional<float> LandGenerator::known_ground_at(const TerrainChunkId& id, float x,
                                                    float z) const {
    const auto corner = from_start(id.corner());
    const auto& hill = library_->start_hill();
    std::shared_ptr<const LandArea> area;
    if (!StartHill::is_all(corner.x + double{x}, corner.z + double{z})) {
        const auto& areas = library_->plan().areas();
        const auto spot = areas.at(corner.x + double{x}, corner.z + double{z});
        area = library_->find(spot.area.id, Need::Now);
        if (!area) {
            return std::nullopt;
        }
    }
    FineGround::Memory memory;
    return TerrainChunk::height_between(x, z, [&](std::size_t column, std::size_t row) {
        const auto east = corner.x + static_cast<double>(column);
        const auto south = corner.z + static_cast<double>(row);
        const auto metres =
            area ? area->height(east, south, memory) - kStartAboveSea : hill.height(east, south);
        return static_cast<float>(std::lround(metres * 100.0)) / 100.0F;
    });
}

std::optional<float> LandGenerator::known_water_at(const TerrainChunkId& id, float x,
                                                   float z) const {
    const auto corner = from_start(id.corner());
    const auto spot = library_->plan().areas().at(corner.x + double{x}, corner.z + double{z});
    const auto area = library_->find(spot.area.id, Need::Now);
    if (!area) {
        return std::nullopt;
    }
    constexpr auto kStep = static_cast<float>(TerrainChunk::kWaterStepMetres);
    constexpr auto kLastCell = static_cast<float>(TerrainChunk::kWaterSamplesPerSide - 2);
    const auto column = std::clamp(std::floor(x / kStep), 0.0F, kLastCell);
    const auto row = std::clamp(std::floor(z / kStep), 0.0F, kLastCell);
    FineGround::Memory memory;
    std::vector<std::int32_t> levels;
    for (const auto& [east, south] : {std::pair{0, 0}, {1, 0}, {0, 1}, {1, 1}}) {
        const auto level = area->water(corner.x + (double{column} + east) * kWaterStep,
                                       corner.z + (double{row} + south) * kWaterStep,
                                       kStepsIntoBanks * kWaterStep, 0.0, memory);
        if (!level) {
            return std::nullopt;
        }
        levels.push_back(stepped(level, 100.0));
    }
    const auto level = WaterSheet{2, std::move(levels)}.level_at(x / kStep - column, z / kStep - row);
    return level ? std::optional{*level / 100.0F} : std::nullopt;
}

bool LandGenerator::is_ready(const TerrainChunkId& id, Need need) const {
    return is_ready(square_at(id.corner(), 1.0), need);
}

bool LandGenerator::is_ready(const OverviewTileId& id, Need need) const {
    return is_ready(square_at(id.corner(), static_cast<double>(id.step_metres())), need);
}

void LandGenerator::prepare_around(const wire::WorldPosition& place) const {
    const auto [x, z] = from_start(place);
    const auto& areas = library_->plan().areas();
    static_cast<void>(library_->find(areas.at(x, z).area.id, Need::Now));
    for (const auto away : {kNearby, 3.0 * kNearby}) {
        for (const auto& [east, south] : {std::pair{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) {
            const auto spot = areas.at(x + away * east, z + away * south);
            static_cast<void>(library_->find(spot.area.id, Need::Later));
        }
    }
}

void LandGenerator::wait_for(const wire::WorldPosition& place) const {
    const auto [x, z] = from_start(place);
    static_cast<void>(library_->get(library_->plan().areas().at(x, z).area.id));
}

void LandGenerator::finish() const {
    library_->finish();
}

LandGenerator::Place LandGenerator::from_start(const wire::WorldPosition& position) const {
    return {metres_from_origin(position.sector_x(), position.local().x()) - start_x_,
            metres_from_origin(position.sector_z(), position.local().z()) - start_z_};
}

LandGenerator::Square LandGenerator::square_at(const wire::WorldPosition& corner,
                                               double metres_apart) const {
    const auto [x, z] = from_start(corner);
    return {x, z, metres_apart};
}

bool LandGenerator::is_ready(const Square& square, Need need) const {
    return LandSquare{square.x, square.z, kLastSample * square.metres_apart}.is_ready(*library_,
                                                                                    need);
}

LandGenerator::Samples LandGenerator::sample(const Square& square, double steps_per_metre) const {
    LandSquare land{square.x, square.z, kLastSample * square.metres_apart};
    land.take_areas(*library_);
    std::vector<std::int32_t> heights;
    heights.reserve(TerrainChunk::kSampleCount);
    for (std::size_t z = 0; z < TerrainChunk::kSamplesPerSide; ++z) {
        for (std::size_t x = 0; x < TerrainChunk::kSamplesPerSide; ++x) {
            heights.push_back(
                stepped(land.height(square.x + static_cast<double>(x) * square.metres_apart,
                                    square.z + static_cast<double>(z) * square.metres_apart),
                        steps_per_metre));
        }
    }
    return {std::move(heights), sample_water(land, square, steps_per_metre)};
}

std::shared_ptr<const WaterSheet> LandGenerator::sample_water(LandSquare& land, const Square& square,
                                                              double steps_per_metre) {
    const bool is_chunk = square.metres_apart < kWaterStep;
    const auto step = is_chunk ? kWaterStep : square.metres_apart;
    const auto side = is_chunk ? TerrainChunk::kWaterSamplesPerSide : OverviewTile::kSamplesPerSide;
    // Of a narrower river the ground between two heights would show no bed.
    const auto narrowest = is_chunk ? 0.0 : step;
    std::vector<std::int32_t> levels;
    levels.reserve(side * side);
    auto has_water = false;
    for (std::size_t z = 0; z < side; ++z) {
        for (std::size_t x = 0; x < side; ++x) {
            const auto level = land.water(square.x + static_cast<double>(x) * step,
                                          square.z + static_cast<double>(z) * step,
                                          kStepsIntoBanks * step, narrowest);
            has_water = has_water || level.has_value();
            levels.push_back(stepped(level, steps_per_metre));
        }
    }
    return has_water ? std::make_shared<const WaterSheet>(side, std::move(levels)) : nullptr;
}

}  // namespace vw::nature
