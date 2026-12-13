#include <VWScanCore/Model/ModelCheck.hpp>

#include <VWScanCore/Model/ModelBox.hpp>

#include <algorithm>
#include <cmath>

namespace vw::scan {
namespace {

template <typename Lists>
bool are_finite(const Lists& lists) {
    return std::ranges::all_of(lists, [](const auto& numbers) {
        return std::ranges::all_of(numbers, [](float number) { return std::isfinite(number); });
    });
}

bool are_finite(const std::vector<avatar::Vector3>& all) {
    return std::ranges::all_of(
        all, [](const auto& v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); });
}

bool fits_together(const Model::Level& level, std::size_t materials) {
    const auto points = level.points.size();
    std::size_t corners = 0;
    for (const auto& part : level.parts) {
        if (part.first_corner != corners || part.corner_count % 3 != 0 || part.material >= materials) {
            return false;
        }
        corners += part.corner_count;
    }
    return points > 0 && level.normals.size() == points && level.picture_places.size() == points &&
           (level.colors.empty() || level.colors.size() == points) && !level.corners.empty() &&
           corners == level.corners.size() &&
           std::ranges::all_of(level.corners, [&](std::uint32_t at) { return at < points; }) &&
           are_finite(level.points) && are_finite(level.normals) && are_finite(level.picture_places) &&
           are_finite(level.colors);
}

bool is_good(const Model::Material& material, std::size_t pictures) {
    const auto is_share = [](float number) { return number >= 0.0F && number <= 1.0F; };
    const auto is_there = [&](const auto& picture) { return !picture || *picture < pictures; };
    return std::ranges::all_of(material.color, is_share) && is_share(material.metal) &&
           is_share(material.roughness) && is_share(material.cut_below) &&
           std::ranges::all_of(material.glow, [](float g) { return g >= 0.0F && g <= 100.0F; }) &&
           is_there(material.color_picture) && is_there(material.normal_picture) &&
           is_there(material.surface_picture) && is_there(material.shade_picture);
}

}  // namespace

ModelTrouble ModelCheck::trouble_with(const Model& model, const ModelLimits& limits) {
    if (model.levels.empty()) {
        return ModelTrouble::kNothingInside;
    }
    if (model.levels.size() > limits.levels) {
        return ModelTrouble::kTooManyLevels;
    }
    if (!std::ranges::all_of(model.materials,
                             [&](const auto& material) { return is_good(material, model.pictures.size()); })) {
        return ModelTrouble::kDamaged;
    }
    std::size_t triangles = 0;
    for (const auto& level : model.levels) {
        if (!fits_together(level, model.materials.size())) {
            return ModelTrouble::kDamaged;
        }
        triangles += level.triangles();
        if (!(ModelBox::of(level.points).longest_side() <= limits.longest_side_metres)) {
            return ModelTrouble::kTooWide;
        }
    }
    return triangles > limits.triangles ? ModelTrouble::kTooManyTriangles : ModelTrouble::kNone;
}

}  // namespace vw::scan
