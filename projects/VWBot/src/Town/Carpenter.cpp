#include <VWBot/Town/Carpenter.hpp>

#include <cmath>
#include <cstdint>

namespace vw::bot {

Carpenter::Carpenter(TownPieces& pieces, const Vector3& spot, float yaw)
    : pieces_(pieces), spot_(spot), turn_(about_y(yaw)) {}

Carpenter Carpenter::at(const Vector3& spot, float yaw) const {
    auto there = *this;
    there.spot_ = spot_ + turn_.turn(spot);
    there.turn_ = turn_ * about_y(yaw);
    return there;
}

void Carpenter::box(const Finish& finish, const Vector3& middle, const Vector3& size, const Rotation& turn) const {
    put(things::Shape::Box, finish, middle, size, turn);
}

void Carpenter::ramp(const Finish& finish, const Vector3& middle, const Vector3& size, const Rotation& turn) const {
    put(things::Shape::Ramp, finish, middle, size, turn);
}

void Carpenter::cylinder(const Finish& finish, const Vector3& middle, float wide, float high,
                         const Rotation& turn) const {
    put(things::Shape::Cylinder, finish, middle, {wide, high, wide}, turn);
}

void Carpenter::cone(const Finish& finish, const Vector3& middle, float wide, float high) const {
    put(things::Shape::Cone, finish, middle, {wide, high, wide}, {});
}

void Carpenter::ball(const Finish& finish, const Vector3& middle, float wide) const {
    put(things::Shape::Ball, finish, middle, {wide, wide, wide}, {});
}

Carpenter::Rotation Carpenter::about_x(float radians) {
    return {.x = std::sin(radians / 2.0F), .w = std::cos(radians / 2.0F)};
}

Carpenter::Rotation Carpenter::about_y(float radians) {
    return {.y = std::sin(radians / 2.0F), .w = std::cos(radians / 2.0F)};
}

Carpenter::Rotation Carpenter::about_z(float radians) {
    return {.z = std::sin(radians / 2.0F), .w = std::cos(radians / 2.0F)};
}

void Carpenter::put(things::Shape shape, const Finish& finish, const Vector3& middle, const Vector3& size,
                    const Rotation& turn) const {
    const auto millimetres = [](float metres) { return static_cast<std::int32_t>(std::lround(metres * 1'000.0F)); };
    const things::ThingSize wanted{millimetres(size.x), millimetres(size.y), millimetres(size.z)};
    pieces_.push_back({.form = {.shape = shape,
                                .material = finish.material,
                                .color = finish.color,
                                .size = things::fitted(shape, wanted)},
                       .pose = {.place = things::ThingPlace::at(spot_ + turn_.turn(middle)),
                                .turn = things::ThingTurn::of(turn_ * turn)}});
}

}  // namespace vw::bot
