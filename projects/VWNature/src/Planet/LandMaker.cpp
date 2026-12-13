#include <VWNature/Planet/LandMaker.hpp>

#include <VWNature/Shape/AreaKeeper.hpp>
#include <VWShared/Terrain/LandSpot.hpp>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <vector>

namespace vw::nature {
namespace {

static_assert(PlanetGround::kWaterStep == TerrainChunk::kWaterStepMetres);

constexpr auto kSteps = 100.0F;

globe::Vector direction_of(const wire::WorldPosition& place) { return place_of(place).up(); }

std::int32_t whole(double steps) { return static_cast<std::int32_t>(std::floor(steps + 0.5)); }

}  // namespace

/// Nobody waits for tiles as they do for the land under their feet, so each kind has its thread.
struct LandMaker::Workshop {
    /// Others ask for a piece in their next step, so only a few of them wait here.
    static constexpr std::size_t kMaxPieces = 128;

    explicit Workshop(const PlanetGround& ground)
        : chunks([&ground](const globe::PieceId& piece, const std::atomic<bool>&) {
              return std::make_shared<const TerrainChunk>(make_chunk(ground, piece));
          }, kMaxPieces),
          tiles([&ground](const globe::PieceId& piece, const std::atomic<bool>&) {
              return std::make_shared<const OverviewTile>(make_tile(ground, piece));
          }, kMaxPieces) {}

    AreaKeeper<globe::PieceId, TerrainChunk> chunks;
    AreaKeeper<globe::PieceId, OverviewTile> tiles;
};

LandMaker::LandMaker(std::shared_ptr<const PlanetGround> ground)
    : ground_(std::move(ground)), workshop_(ground_ ? std::make_shared<Workshop>(*ground_) : nullptr) {}

bool LandMaker::is_ready(const globe::PieceId& piece, Need need) const {
    if (!ground_) {
        return true;
    }
    const auto is_ready_in = [&](auto& pieces) {
        // The thread for pieces must not wait for an area while others need a piece.
        return pieces.has(piece) || (ground_->is_ready(piece, need) && pieces.find(piece, need) != nullptr);
    };
    return piece.level == globe::PieceId::kFinest ? is_ready_in(workshop_->chunks) : is_ready_in(workshop_->tiles);
}

TerrainChunk LandMaker::chunk(const globe::PieceId& piece) const {
    if (workshop_) {
        return *workshop_->chunks.get(piece);
    }
    return {piece, kFirstVersion, std::vector(TerrainChunk::kSampleCount, whole(kLevelMetres * kSteps)), nullptr};
}

OverviewTile LandMaker::tile(const globe::PieceId& piece) const {
    if (workshop_) {
        return *workshop_->tiles.get(piece);
    }
    const auto level = whole(double{kLevelMetres} / double{OverviewTile::height_unit(piece.level)});
    return {piece, kFirstVersion, std::vector(TerrainChunk::kSampleCount, level)};
}

TerrainChunk LandMaker::make_chunk(const PlanetGround& ground, const globe::PieceId& piece) {
    std::vector<std::int32_t> heights(TerrainChunk::kSampleCount);
    // Rounded as in PlanetGround::known_height.
    std::ranges::transform(ground.heights(piece), heights.begin(),
                           [](float metres) { return static_cast<std::int32_t>(std::lround(metres * kSteps)); });
    return {piece, kFirstVersion, std::move(heights), ground.water(piece)};
}

OverviewTile LandMaker::make_tile(const PlanetGround& ground, const globe::PieceId& piece) {
    const auto unit = double{OverviewTile::height_unit(piece.level)};
    std::vector<std::int32_t> heights(TerrainChunk::kSampleCount);
    std::ranges::transform(ground.heights(piece), heights.begin(),
                           [&](float metres) { return whole(double{metres} / unit); });
    const auto water = ground.water(piece);
    if (!water) {
        return {piece, kFirstVersion, std::move(heights)};
    }
    std::vector<std::int32_t> levels{water->levels().begin(), water->levels().end()};
    for (auto& level : levels) {
        if (level != WaterSheet::kNone) {
            level = whole(level / PlanetGround::kStepsPerMetre / unit);
        }
    }
    return {piece, kFirstVersion, std::move(heights),
            std::make_shared<const WaterSheet>(TerrainChunk::kWaterSamplesPerSide, std::move(levels))};
}

float LandMaker::ground_at(const wire::WorldPosition& place) const {
    if (const auto known = known_ground_at(place)) {
        return *known;
    }
    const auto spot = LandSpot::at(place);
    return chunk(spot.piece).height_at(spot.column, spot.row);
}

std::optional<float> LandMaker::known_ground_at(const wire::WorldPosition& place) const {
    return ground_ ? ground_->known_height(direction_of(place)) : kLevelMetres;
}

std::optional<float> LandMaker::known_water_at(const wire::WorldPosition& place) const {
    const auto level = ground_ ? ground_->known_water(direction_of(place)) : std::nullopt;
    return level ? std::optional{static_cast<float>(*level)} : std::nullopt;
}

void LandMaker::prepare_around(const wire::WorldPosition& place) const {
    if (ground_) {
        ground_->prepare_around(direction_of(place));
    }
}

void LandMaker::finish() const {
    if (workshop_) {
        workshop_->chunks.finish();
        workshop_->tiles.finish();
        ground_->finish();
    }
}

}  // namespace vw::nature
