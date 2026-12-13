#include <VWPhysics/Shapes/HullMass.hpp>

#include <array>
#include <cmath>
#include <utility>

namespace vw::physics {
namespace {

using globe::Vector;
using Square = std::array<std::array<double, 3>, 3>;

constexpr Square kOne{{{1.0, 0.0, 0.0}, {0.0, 1.0, 0.0}, {0.0, 0.0, 1.0}}};

/// The sums of 1, x and x times x over all the mass, with one kilogram in a cubic metre.
struct Sums {
    double volume = 0.0;
    Vector first;
    Square second{};

    void add_outer(const Vector& v, double factor) {
        const std::array<double, 3> k{v.x, v.y, v.z};
        for (std::size_t i = 0; i < 3; ++i) {
            for (std::size_t j = 0; j < 3; ++j) {
                second[i][j] += factor * k[i] * k[j];
            }
        }
    }
    /// The pyramid between the origin and a triangle.
    void add(const Vector& a, const Vector& b, const Vector& c) {
        const auto six = a.dot(b.cross(c));
        const auto all = a + b + c;
        volume += six / 6.0;
        first = first + all * (six / 24.0);
        for (const auto& v : {a, b, c, all}) {
            add_outer(v, six / 120.0);
        }
    }
};

[[nodiscard]] Sums sums_of(const Hull& hull, const Vector& origin) {
    Sums sums;
    for (std::uint32_t i = 0; i < hull.side_count; ++i) {
        const auto& side = hull.sides[i];
        const auto corner = [&](std::uint32_t k) {
            return hull.corners[side.corners[k]].wide() - origin;
        };
        for (std::uint32_t k = 2; k < side.count; ++k) {
            sums.add(corner(0), corner(k - 1), corner(k));
        }
    }
    return sums;
}

/// Turns `m` until only its diagonal is left and returns the columns of that turn. After
/// Jacobi (1846), as in Golub and Van Loan, Matrix Computations, 8.5.
[[nodiscard]] Square straighten(Square& m) {
    auto axes = kOne;
    constexpr int kRounds = 12;
    constexpr double kNothing = 1.0e-12;
    for (int round = 0; round < kRounds; ++round) {
        for (const auto& [p, q] : {std::pair{0U, 1U}, std::pair{0U, 2U}, std::pair{1U, 2U}}) {
            const auto size = m[0][0] + m[1][1] + m[2][2];
            if (std::fabs(m[p][q]) <= kNothing * size) {
                continue;
            }
            const auto theta = (m[q][q] - m[p][p]) / (2.0 * m[p][q]);
            const auto t = (theta >= 0.0 ? 1.0 : -1.0) /
                           (std::fabs(theta) + std::sqrt(theta * theta + 1.0));
            const auto c = 1.0 / std::sqrt(t * t + 1.0);
            const auto s = t * c;
            for (std::size_t k = 0; k < 3; ++k) {
                const auto kp = m[k][p];
                const auto kq = m[k][q];
                m[k][p] = c * kp - s * kq;
                m[k][q] = s * kp + c * kq;
            }
            for (std::size_t k = 0; k < 3; ++k) {
                const auto pk = m[p][k];
                const auto qk = m[q][k];
                m[p][k] = c * pk - s * qk;
                m[q][k] = s * pk + c * qk;
                const auto ap = axes[k][p];
                const auto aq = axes[k][q];
                axes[k][p] = c * ap - s * aq;
                axes[k][q] = s * ap + c * aq;
            }
        }
    }
    return axes;
}

/// After Shepperd, Quaternion from Rotation Matrix (1978): from the largest part.
[[nodiscard]] Turn turn_of(const Square& m) {
    const auto trace = m[0][0] + m[1][1] + m[2][2];
    std::array<double, 4> q{};
    if (trace > 0.0) {
        q = {m[2][1] - m[1][2], m[0][2] - m[2][0], m[1][0] - m[0][1], 1.0 + trace};
    } else {
        const std::size_t i = m[0][0] >= m[1][1] ? (m[0][0] >= m[2][2] ? 0U : 2U)
                                                 : (m[1][1] >= m[2][2] ? 1U : 2U);
        const auto j = (i + 1) % 3;
        const auto k = (i + 2) % 3;
        q[i] = 1.0 + m[i][i] - m[j][j] - m[k][k];
        q[j] = m[j][i] + m[i][j];
        q[k] = m[k][i] + m[i][k];
        q[3] = m[k][j] - m[j][k];
    }
    const auto shrink = 1.0 / std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
    return {static_cast<float>(q[0] * shrink), static_cast<float>(q[1] * shrink),
            static_cast<float>(q[2] * shrink), static_cast<float>(q[3] * shrink)};
}

[[nodiscard]] float larger_size(float a, float b) { return a > std::fabs(b) ? a : std::fabs(b); }

}  // namespace

void HullMass::settle(Hull& hull) {
    const auto inside = hull.corners[0].wide();
    auto sums = sums_of(hull, inside);
    const auto middle = sums.first * (1.0 / sums.volume);
    sums.add_outer(middle, -sums.volume);
    const auto axes = straighten(sums.second);

    hull.middle = Real3::from(inside + middle);
    hull.turn = turn_of(axes);
    hull.cubic_metres = static_cast<float>(sums.volume);
    const auto spread = [&](std::size_t i) { return sums.second[i][i] / sums.volume; };
    hull.inertia = Real3::from({spread(1) + spread(2), spread(0) + spread(2),
                                spread(0) + spread(1)});

    const auto back = hull.turn.back();
    for (std::uint32_t i = 0; i < hull.corner_count; ++i) {
        auto& corner = hull.corners[i];
        corner = back.apply(corner - hull.middle);
        hull.half = {larger_size(hull.half.x, corner.x), larger_size(hull.half.y, corner.y),
                     larger_size(hull.half.z, corner.z)};
        hull.reach = larger_size(hull.reach, corner.length());
    }
    for (std::uint32_t i = 0; i < hull.side_count; ++i) {
        hull.sides[i].normal = back.apply(hull.sides[i].normal).normalized();
    }
    for (std::uint32_t i = 0; i < hull.direction_count; ++i) {
        hull.directions[i] = back.apply(hull.directions[i]).normalized();
    }
}

}  // namespace vw::physics
