#pragma once

#include <VWClientCore/World/Scene.hpp>
#include <VWShared/Terrain/TerrainMap.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>

namespace vw::client {

/// A few metres of land in a scene. The way from the scene to the globe and into a piece of
/// land is long. Over so short a distance it is as good as straight, so it is worked out once
/// for the whole area, and then each height takes only a few sums.
class LandArea {
public:
    static constexpr float kMetres = 8.0F;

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
    /// where it lies in another piece of land than the middle of the area, or in none.
    [[nodiscard]] std::optional<float> height_at(float x, float y, float z) const {
        const auto spot = spot_at(x, y, z);
        return spot ? std::optional{seen(x, z, chunk_->height_at(spot->column, spot->row))} : std::nullopt;
    }
    /// The same for the surface of the water.
    [[nodiscard]] std::optional<float> water_at(float x, float y, float z) const {
        const auto spot = spot_at(x, y, z);
        return spot ? std::optional{seen(x, z, std::max(chunk_->water_at(spot->column, spot->row).value_or(kSeaLevelMetres),
                                                        kSeaLevelMetres))}
                    : std::nullopt;
    }

private:
    struct Spot {
        float column = 0.0F;
        float row = 0.0F;
    };

    [[nodiscard]] std::optional<Spot> spot_at(float x, float y, float z) const {
        if (chunk_ == nullptr) {
            return std::nullopt;
        }
        const auto east = x - middle_.x();
        const auto up = y - middle_.y();
        const auto south = z - middle_.z();
        const Spot spot{spot_.column + east_.column * east + up_.column * up + south_.column * south,
                        spot_.row + east_.row * east + up_.row * up + south_.row * south};
        constexpr auto kLast = static_cast<float>(globe::PieceId::kCells);
        const bool is_inside = spot.column >= 0.0F && spot.column <= kLast && spot.row >= 0.0F && spot.row <= kLast;
        return is_inside ? std::optional{spot} : std::nullopt;
    }
    /// What lies so many metres above height 0, as a height in the scene.
    [[nodiscard]] float seen(float x, float z, float height) const {
        return sea_ + sea_rises_x_ * (x - middle_.x()) + sea_rises_z_ * (z - middle_.z()) + height * upright_;
    }

    std::int32_t column_ = std::numeric_limits<std::int32_t>::max();
    std::int32_t row_ = 0;
    /// Null where the land is not known.
    const TerrainChunk* chunk_ = nullptr;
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
