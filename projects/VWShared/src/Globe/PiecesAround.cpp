#include <VWShared/Globe/PiecesAround.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <set>
#include <utility>

namespace vw::globe {
namespace {

/// From a direction to the nearest point of a side, all on a ball of radius 1.
double length_to_side(const Vector& point, const Vector& from, const Vector& to) {
    const auto across = from.cross(to).normalized();
    const auto below = point - across * point.dot(across);
    // A quarter of the planet away from the whole side, nothing of it is nearest.
    constexpr auto kNothing = 1.0e-9;
    const auto is_between = below.length() > kNothing && from.cross(below).dot(across) >= 0.0 &&
                            below.cross(to).dot(across) >= 0.0;
    return is_between ? (point - below.normalized()).length()
                      : std::min((point - from).length(), (point - to).length());
}

}  // namespace

double PiecesAround::metres_to(const PieceId& piece, const Place& place) {
    constexpr auto kLast = PieceId::kCells;
    const auto point = place.up();
    if (PieceId::containing(point, piece.level) == piece) {
        return 0.0;
    }
    const std::array<Vector, 4> corners{piece.direction_at(0, 0), piece.direction_at(kLast, 0),
                                        piece.direction_at(kLast, kLast), piece.direction_at(0, kLast)};
    auto nearest = length_to_side(point, corners[3], corners[0]);
    for (std::size_t i = 0; i + 1 < corners.size(); ++i) {
        nearest = std::min(nearest, length_to_side(point, corners[i], corners[i + 1]));
    }
    return nearest * Ball::kRadiusMetres;
}

std::vector<PiecesAround::Near> PiecesAround::within(double metres, const Place& place,
                                                     std::uint8_t level) {
    std::vector<Near> found{{PieceId::containing(place.up(), level), 0.0}};
    std::set<PieceId> known{found.front().piece};
    for (std::size_t i = 0; i < found.size(); ++i) {
        for (const auto& next : found[i].piece.neighbours()) {
            if (known.insert(next).second) {
                if (const auto away = metres_to(next, place); away < metres) {
                    found.push_back({next, away});
                }
            }
        }
    }
    std::ranges::sort(found, {}, [](const Near& near) { return std::pair{near.metres, near.piece}; });
    return found;
}

}  // namespace vw::globe
