#include <VWClientCore/Scene/SceneModels.hpp>

#include <algorithm>
#include <cmath>
#include <tuple>

namespace vw::client {

std::uint32_t SceneModels::add(const SceneModel& model) {
    const auto number = static_cast<std::uint32_t>(models_.size());
    Needs needs{.first_mesh = static_cast<std::uint32_t>(meshes_.size()),
                .levels = static_cast<std::uint8_t>(
                    std::clamp<std::size_t>(model.levels, 1, SceneModel::kMostLevels))};
    for (std::uint32_t level = 0; level < needs.levels; ++level) {
        if (level + 1U < needs.levels) {
            needs.pixels[level] = std::sqrt(kSmallestTriangle / (kFacing * model.triangle_areas[level]));
        }
        order_.push_back(static_cast<std::uint32_t>(meshes_.size()));
        meshes_.push_back({number, level});
    }
    models_.push_back(model);
    needs_.push_back(needs);
    std::ranges::sort(order_, {}, [&](std::uint32_t mesh) {
        return std::tuple{models_[meshes_[mesh].model].state, mesh};
    });
    return number;
}

}  // namespace vw::client
