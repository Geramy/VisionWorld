#include <VWPhysics/Contacts/AsShape.hpp>
#include <VWPhysics/Contacts/FaceClip.hpp>
#include <VWPhysics/Ground/GroundTouch.hpp>

#include <cmath>
#include <type_traits>

namespace vw::physics {
namespace {

/// Ground this much alike counts as one slope: 3.6 degrees.
constexpr float kSameSlope = 0.998F;

struct CellRange {
    std::uint32_t first = 0;
    std::uint32_t last = 0;
    bool is_empty = true;
};

[[nodiscard]] CellRange cells_between(float from, float to) {
    constexpr auto kCells = static_cast<float>(GroundWindow::kCells);
    if (to < 0.0F || from >= kCells) {
        return {};
    }
    const auto first = std::floor(between(from, 0.0F, kCells - 1.0F));
    const auto last = std::floor(between(to, 0.0F, kCells - 1.0F));
    return {static_cast<std::uint32_t>(first), static_cast<std::uint32_t>(last), false};
}

[[nodiscard]] Face triangle(const Real3& a, const Real3& b, const Real3& c) {
    Face face;
    face.normal = (b - a).cross(c - a).normalized();
    face.corners[0] = a;
    face.corners[1] = b;
    face.corners[2] = c;
    face.count = 3;
    return face;
}

}  // namespace

float GroundTouch::margin_towards(const Real3& normal) const {
    const auto closing = -travel_.dot(normal);
    return kMargin + (closing > 0.0F ? closing : 0.0F);
}

void GroundTouch::look_at(const GroundPatch& patch, std::uint32_t patch_number) {
    to_origin_ = Real3::from(patch.origin - place_);
    const auto middle = -to_origin_;
    const auto reach = shape_.reach + kMargin;
    const auto falls = -travel_.dot(patch.up);
    const auto lowest = middle.dot(patch.up) - reach - (falls > 0.0F ? falls : 0.0F);
    if (lowest > patch.highest) {
        return;
    }
    const auto wide = [&](const Real3& per_metre) {
        // The origin lies in the middle of the patch.
        constexpr auto kHalf = static_cast<float>(GroundWindow::kCells / 2);
        const auto at = kHalf + middle.dot(per_metre);
        const auto moved = travel_.dot(per_metre);
        const auto around = reach * per_metre.length() + 0.02F;
        return cells_between(at - around + (moved < 0.0F ? moved : 0.0F),
                             at + around + (moved > 0.0F ? moved : 0.0F));
    };
    const auto columns = wide(patch.columns_per_metre);
    const auto rows = wide(patch.rows_per_metre);
    if (columns.is_empty || rows.is_empty) {
        return;
    }
    for (auto row = rows.first; row <= rows.last; ++row) {
        for (auto column = columns.first; column <= columns.last; ++column) {
            look_at_cell(patch, column, row,
                         (patch_number * GroundWindow::kCells + row) * GroundWindow::kCells +
                             column);
        }
    }
}

void GroundTouch::look_at_cell(const GroundPatch& patch, std::uint32_t column, std::uint32_t row,
                               std::uint32_t mark) {
    const auto at = [&](std::uint32_t c, std::uint32_t r) {
        return to_origin_ + patch.corner(c, r);
    };
    const auto near_left = at(column, row);
    const auto near_right = at(column + 1, row);
    const auto far_left = at(column, row + 1);
    const auto far_right = at(column + 1, row + 1);
    const auto number = (mark * 8U) << 15U;
    const bool left = patch.turns_left;
    stand_on({triangle(near_left, left ? near_right : far_left, left ? far_left : near_right),
              number + (1U << 15U)});
    stand_on({triangle(far_right, left ? far_left : near_right, left ? near_right : far_left),
              number + (2U << 15U)});

    lean_on({near_right, far_left}, near_left, far_right, number + (3U << 15U));
    if (row > 0) {
        lean_on({near_left, near_right}, far_left, at(column + 1, row - 1), number + (4U << 15U));
    }
    if (column > 0) {
        lean_on({near_left, far_left}, near_right, at(column - 1, row + 1), number + (5U << 15U));
    }
}

void GroundTouch::stand_on(const Triangle& triangle) {
    const auto& normal = triangle.face.normal;
    const auto height = -normal.dot(triangle.face.corners[0]);
    const auto margin = margin_towards(normal);
    if (height > shape_.reach + margin) {
        return;
    }
    static_cast<void>(as_shape(shape_, hulls_, {}, turn_, [&]<typename T>(const T& shape) {
        const FaceClip::Marks marks{0, triangle.mark};
        PointPile found;
        if constexpr (std::is_same_v<T, Round>) {
            FaceClip::add_points(triangle.face, shape.line, shape.radius, margin, marks, found);
        } else {
            if (height <= shape.reach(-normal) + margin) {
                FaceClip::add_points(triangle.face, shape.face_towards(-normal), margin, marks,
                                     found);
            }
        }
        if (!found.is_empty()) {
            pile_for(normal).take(found);
        }
        return true;
    }));
}

void GroundTouch::lean_on(const Segment& edge, const Real3& beyond_a, const Real3& beyond_b,
                          std::uint32_t mark) {
    // Nearly level ground has no edges that matter.
    constexpr float kSharp = 0.03F;
    const auto way = edge.to - edge.from;
    const auto squared = way.dot(way);
    const auto into = [&](const Real3& corner) {
        const auto out = corner - edge.from;
        return (out - way * (out.dot(way) / squared)).normalized();
    };
    const auto into_a = into(beyond_a);
    const auto into_b = into(beyond_b);
    const auto ridge = into_a + into_b;
    if (ridge.dot(ridge) < kSharp * kSharp || ridge.dot(edge.from) < 0.0F) {
        // A ridge bends away from the thing above it; what bends towards it is a valley.
        return;
    }
    const auto part = between(-edge.from.dot(way) / squared, 0.0F, 1.0F);
    const auto nearest = edge.at(part);
    const auto furthest = shape_.reach + kMargin + travel_.length();
    if (nearest.dot(nearest) > furthest * furthest) {
        return;
    }

    static_cast<void>(as_shape(shape_, hulls_, {}, turn_, [&]<typename T>(const T& shape) {
        Manifold touch;
        const auto margin = margin_towards(-nearest.normalized());
        if (!RoundTouch::find(shape, Round{edge, 0.0F}, margin, touch)) {
            return false;
        }
        // Only the directions between those of the two slopes belong to the edge.
        constexpr float kSlack = 0.01F;
        const auto normal = -touch.normal;
        if (normal.dot(into_a) > kSlack || normal.dot(into_b) > kSlack) {
            return false;
        }
        PointPile found;
        for (std::uint32_t i = 0; i < touch.count; ++i) {
            found.add(touch.points[i].arm, touch.points[i].gap, mark + i);
        }
        pile_for(normal).take(found);
        return true;
    }));
}

PointPile& GroundTouch::pile_for(const Real3& normal) {
    std::uint32_t best = 0;
    float most = -2.0F;
    for (std::uint32_t i = 0; i < count_; ++i) {
        const auto alike = piles_[i].normal.dot(normal);
        if (alike > most) {
            most = alike;
            best = i;
        }
    }
    if (most < kSameSlope && count_ < kMostManifolds) {
        piles_[count_].normal = normal;
        return piles_[count_++].points;
    }
    return piles_[best].points;
}

std::uint32_t GroundTouch::write(std::array<Manifold, kMostManifolds>& manifolds) const {
    for (std::uint32_t i = 0; i < count_; ++i) {
        manifolds[i] = {};
        manifolds[i].normal = piles_[i].normal;
        piles_[i].points.reduce_into(manifolds[i]);
    }
    return count_;
}

}  // namespace vw::physics
