#include <VWClientCore/Hud/RowPlane.hpp>

#include <VWClientCore/Body/BodyMath.hpp>

namespace vw::client {
namespace {

using avatar::Vector3;

Vector3 vector(const wire::Vec3& v) {
    return {v.x(), v.y(), v.z()};
}

}  // namespace

RowPlane RowPlane::of(const Vector3& eye, std::span<const RoundTarget> discs) {
    const auto way_to = [&](const RoundTarget& disc) { return body::unit(vector(disc.centre) - eye); };
    const auto ahead = body::unit(way_to(discs.front()) + way_to(discs.back()));
    Vector3 along{};
    for (const auto& disc : discs) {
        along = along + body::unit(vector(disc.right));
    }
    const auto right = body::unit(along - ahead * body::dot(along, ahead));
    RowPlane row{.ahead = ahead, .right = right, .up = body::cross(right, ahead), .spots = {}};
    for (const auto& disc : discs) {
        const auto way = way_to(disc);
        const auto on_plane = way * (1.0F / body::dot(way, ahead));
        row.spots.push_back({body::dot(on_plane, row.right), body::dot(on_plane, row.up)});
    }
    return row;
}

}  // namespace vw::client
