#pragma once

#include <VWShared/Globe/Place.hpp>

namespace vw::globe {

/// Three straight axes that touch the planet at one place: x to the right, y up and z
/// towards the viewer. Near that place the ground is almost level in them, so showing and
/// walking can use small numbers. It is never sent or stored.
class LocalFrame {
public:
    /// x points east and -z north. At the poles, where every way is south or north, -z
    /// points along the meridian of longitude 180 at the north pole and 0 at the south pole.
    [[nodiscard]] static LocalFrame facing_north(const Place& origin);

    /// -z points along `ahead` as far as that is level. It must not point straight up or down.
    [[nodiscard]] static LocalFrame facing(const Place& origin, const Vector& ahead);

    /// The same frame moved to touch the planet elsewhere, without turning it more than the
    /// ground bends on the straight way there. What is drawn in the one can be drawn in
    /// the other without a jump, see from().
    [[nodiscard]] LocalFrame carried_to(const Place& origin) const;

    [[nodiscard]] const Place& origin() const { return origin_; }
    [[nodiscard]] const Vector& right() const { return right_; }
    [[nodiscard]] const Vector& up() const { return up_; }
    [[nodiscard]] const Vector& back() const { return back_; }

    /// A place, in metres along the axes of this frame.
    [[nodiscard]] Vector from(const Place& place) const { return turn_from(place - origin_); }
    /// What lies `local` metres from the origin.
    [[nodiscard]] Place at(const Vector& local) const {
        return Place::at(origin_.from_centre() + turn_to(local));
    }

    /// The same for directions and speeds: from the axes of the planet, and back.
    [[nodiscard]] Vector turn_from(const Vector& way) const {
        return {way.dot(right_), way.dot(up_), way.dot(back_)};
    }
    [[nodiscard]] Vector turn_to(const Vector& local) const {
        return right_ * local.x + up_ * local.y + back_ * local.z;
    }

private:
    LocalFrame(const Place& origin, const Vector& right, const Vector& up)
        : origin_(origin), right_(right), up_(up), back_(right.cross(up)) {}

    Place origin_;
    Vector right_;
    Vector up_;
    Vector back_;
};

}  // namespace vw::globe
