#pragma once

#include <VWShared/Avatar/Rotation.hpp>
#include <VWShared/Avatar/Vector3.hpp>

#include <optional>

namespace vw::scan {

/// Decides when a camera that is carried round a thing should take the next picture: far
/// enough from the last one to show something new, near enough to overlap, and held still.
class PictureMoment {
public:
    struct Camera {
        double seconds = 0.0;
        avatar::Vector3 position;
        avatar::Rotation turn;
    };

    explicit PictureMoment(const avatar::Vector3& middle) : middle_(middle) {}

    /// Call for every frame in which the place of the camera is well known.
    [[nodiscard]] bool is_now(const Camera& camera);

    /// Call when the place of the camera is lost, so that nothing is compared across the gap.
    void lose_place() { before_.reset(); }

    void picture_taken(const Camera& camera) { last_picture_ = camera; }

    /// True when the last frame moved too fast for a sharp picture.
    [[nodiscard]] bool is_too_fast() const { return is_too_fast_; }

private:
    [[nodiscard]] bool shows_something_new(const Camera& camera) const;

    avatar::Vector3 middle_;
    std::optional<Camera> before_;
    std::optional<Camera> last_picture_;
    double still_since_ = 0.0;
    bool is_too_fast_ = false;
};

}  // namespace vw::scan
