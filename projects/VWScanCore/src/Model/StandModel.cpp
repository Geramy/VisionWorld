#include <VWScanCore/Model/StandModel.hpp>

#include <algorithm>

namespace vw::scan {

Model standing(Model model, float metres, bool is_tipped) {
    const auto upright = [is_tipped](const avatar::Vector3& v) {
        return is_tipped ? avatar::Vector3{v.x, v.z, -v.y} : v;
    };
    for (auto& level : model.levels) {
        std::ranges::transform(level.points, level.points.begin(),
                               [&](const auto& point) { return upright(point) * metres; });
        std::ranges::transform(level.normals, level.normals.begin(), upright);
    }
    return model;
}

}  // namespace vw::scan
