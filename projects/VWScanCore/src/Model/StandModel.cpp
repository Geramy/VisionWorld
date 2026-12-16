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
    for (auto& part : model.parts) {
        part.pivot = upright(part.pivot) * metres;
    }
    for (auto& anim : model.animations) {
        for (auto& track : anim.tracks) {
            for (auto& t : track.translations) {
                const auto v = upright({t[0], t[1], t[2]}) * metres;
                t = {v.x, v.y, v.z};
            }
            if (is_tipped) {
                for (auto& q : track.rotations) {
                    q = {q[0], q[2], -q[1], q[3]};
                }
            }
        }
    }
    return model;
}

}  // namespace vw::scan
