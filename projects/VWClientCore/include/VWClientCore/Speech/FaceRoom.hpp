#pragma once

#include <optional>
#include <span>

namespace vw::client {

/// Keeps a plate of text from covering the faces behind it.
class FaceRoom {
public:
    /// A face as it appears on the plane of the plate, in metres from the middle of the
    /// plate's lower edge.
    struct Face {
        float across;
        float up;
        float radius;
    };

    /// How far the plate has to rise so that it covers none of `faces`. Empty when that is
    /// more than `most`.
    [[nodiscard]] static std::optional<float> lift(float half_width, float height,
                                                   std::span<const Face> faces, float most);
};

}  // namespace vw::client
