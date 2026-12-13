#include <VWClientCore/Speech/FaceRoom.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {

std::optional<float> FaceRoom::lift(float half_width, float height, std::span<const Face> faces,
                                    float most) {
    auto lift = 0.0F;
    const auto is_covered = [&](const Face& face) {
        return std::abs(face.across) < half_width + face.radius && face.up + face.radius > lift &&
               face.up - face.radius < lift + height;
    };
    // Each round rises above one more face.
    for (auto covered = std::ranges::find_if(faces, is_covered); covered != faces.end();
         covered = std::ranges::find_if(faces, is_covered)) {
        lift = covered->up + covered->radius;
        if (lift > most) {
            return std::nullopt;
        }
    }
    return lift;
}

}  // namespace vw::client
