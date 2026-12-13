#pragma once

#include <VWBot/Town/Finish.hpp>
#include <VWBot/Town/TownPiece.hpp>
#include <VWShared/Avatar/Rotation.hpp>
#include <VWShared/Avatar/Vector3.hpp>
#include <VWShared/Things/Shape.hpp>

namespace vw::bot {

/// Puts pieces together around a spot in the city: x to the right, y up and z to the front of
/// what is built there. All in metres, and places are those of the middle of a piece.
class Carpenter {
public:
    using Vector3 = avatar::Vector3;
    using Rotation = avatar::Rotation;

    /// `pieces` must outlive this.
    Carpenter(TownPieces& pieces, const Vector3& spot, float yaw = 0.0F);

    /// Somewhere else in what is built here.
    [[nodiscard]] Carpenter at(const Vector3& spot, float yaw = 0.0F) const;

    void box(const Finish& finish, const Vector3& middle, const Vector3& size, const Rotation& turn = {}) const;
    /// Its lowest edge lies at -z and its highest at +z.
    void ramp(const Finish& finish, const Vector3& middle, const Vector3& size, const Rotation& turn = {}) const;
    void cylinder(const Finish& finish, const Vector3& middle, float wide, float high, const Rotation& turn = {}) const;
    void cone(const Finish& finish, const Vector3& middle, float wide, float high) const;
    void ball(const Finish& finish, const Vector3& middle, float wide) const;

    [[nodiscard]] static Rotation about_x(float radians);
    [[nodiscard]] static Rotation about_y(float radians);
    [[nodiscard]] static Rotation about_z(float radians);

private:
    void put(things::Shape shape, const Finish& finish, const Vector3& middle, const Vector3& size,
             const Rotation& turn) const;

    TownPieces& pieces_;
    Vector3 spot_;
    Rotation turn_;
};

}  // namespace vw::bot
