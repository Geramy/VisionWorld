#pragma once

#include <VWClientCore/World/Scene.hpp>
#include <VWShared/Terrain/TerrainMap.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>

namespace vw::client {

/// A few metres of land in a scene. The way from the scene to the globe and into a piece of
/// land is long. Over so short a distance it is as good as straight, so it is worked out once
/// for the whole area, and then each height takes only a few sums.
class LandArea {
public:
    static constexpr float kMetres = 16.0F;

    /// The number of an area along an axis.
    [[nodiscard]] static std::int32_t number_of(float metres) {
        return static_cast<std::int32_t>(std::floor(metres / kMetres));
    }

    /// Nowhere.
    LandArea() = default;
    /// `land` must outlive this and stay as it is.
    LandArea(const TerrainMap& land, const Scene& scene, std::int32_t column, std::int32_t row);

    [[nodiscard]] bool is_at(std::int32_t column, std::int32_t row) const {
        return column == column_ && row == row_;
    }

    /// The height of the land in the scene below or above a place in or near this area. Empty
    /// where there is none, and in the rare places where another side of the globe begins.
    [[nodiscard]] std::optional<float> height_at(float x, float y, float z) const {
        const auto spot = spot_at(x, y, z);
        return spot ? std::optional{seen(x, z, spot->chunk->height_at(spot->column, spot->row))} : std::nullopt;
    }
    /// The same for the surface of the water.
    [[nodiscard]] std::optional<float> water_at(float x, float y, float z) const {
        const auto spot = spot_at(x, y, z);
        return spot ? std::optional{seen(x, z, std::max(spot->chunk->water_at(spot->column, spot->row).value_or(kSeaLevelMetres),
                                                        kSeaLevelMetres))}
                    : std::nullopt;
    }

private:
    /// In cells, from the corner of the piece in the middle.
    struct Spot {
        float column = 0.0F;
        float row = 0.0F;
    };
    struct Found {
        const TerrainChunk* chunk;
        float column;
        float row;
    };

    [[nodiscard]] std::optional<Found> spot_at(float x, float y, float z) const {
        const auto east = x - middle_.x();
        const auto up = y - middle_.y();
        const auto south = z - middle_.z();
        Found spot{nullptr, spot_.column + east_.column * east + up_.column * up + south_.column * south,
                   spot_.row + east_.row * east + up_.row * up + south_.row * south};
        const auto is_inside = [](float along) { return along >= 0.0F && along <= kCells; };
        std::size_t piece = 0;
        if (!is_inside(spot.column)) {
            spot.column -= beside_.column;
            piece += 1;
        }
        if (!is_inside(spot.row)) {
            spot.row -= beside_.row;
            piece += 2;
        }
        spot.chunk = chunks_[piece];
        return spot.chunk != nullptr && is_inside(spot.column) && is_inside(spot.row) ? std::optional{spot} : std::nullopt;
    }
    /// What lies so many metres above height 0, as a height in the scene.
    [[nodiscard]] float seen(float x, float z, float height) const {
        return sea_ + sea_rises_x_ * (x - middle_.x()) + sea_rises_z_ * (z - middle_.z()) + height * upright_;
    }

    std::int32_t column_ = std::numeric_limits<std::int32_t>::max();
    std::int32_t row_ = 0;
    static constexpr auto kCells = static_cast<float>(globe::PieceId::kCells);
    /// The piece below the middle, the next one along the columns, along the rows, and along both.
    /// Null where the land is not known.
    std::array<const TerrainChunk*, 4> chunks_{};
    /// Where the next ones begin.
    Spot beside_;
    /// On the ground.
    wire::Vec3 middle_;
    Spot spot_;
    /// How far one gets in the piece with each metre along the axes of the scene.
    Spot east_;
    Spot up_;
    Spot south_;
    /// Height 0 at the middle, in the scene, and how it goes on from there.
    float sea_ = 0.0F;
    float sea_rises_x_ = 0.0F;
    float sea_rises_z_ = 0.0F;
    /// What a metre of height is in the scene: a little less than one far from its origin.
    float upright_ = 1.0F;
};

}  // namespace vw::client
