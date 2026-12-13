#pragma once

#include <VWPhysics/Contacts/IPolytope.hpp>

#include <array>
#include <cstddef>

namespace vw::physics {

/// The nearest points of a segment and a shape with flat sides, after Gilbert, Johnson and
/// Keerthi. The work is in the difference of the two: how near it comes to nothing.
class Nearest {
public:
    struct Result {
        Real3 on_shape;
        Real3 on_line;
        float metres = 0.0F;
        /// The line goes through the shape, and the points mean nothing.
        bool is_inside = false;
    };

    template <Polytope Shape>
    [[nodiscard]] static Result between_line_and(const Shape& shape, const Segment& line) {
        Nearest search;
        auto way = shape.middle() - line.from;
        for (int tries = 0; tries < kMostTries; ++tries) {
            const auto on_shape = shape.corner_towards(-way);
            const auto on_line = line.to.dot(way) > line.from.dot(way) ? line.to : line.from;
            if (!search.take(on_shape, on_line, way)) {
                break;
            }
            if (search.is_inside_) {
                return {{}, {}, 0.0F, true};
            }
            way = search.nearest_;
            if (way.dot(way) < kTouching) {
                return {{}, {}, 0.0F, true};
            }
        }
        return search.result();
    }

private:
    static constexpr int kMostTries = 24;
    static constexpr float kTouching = 1.0e-10F;

    struct Corner {
        Real3 difference;
        Real3 on_shape;
        Real3 on_line;
        float part = 0.0F;
    };

    /// Adds a corner of the difference in direction -way. False when it brings nothing.
    [[nodiscard]] bool take(const Real3& on_shape, const Real3& on_line, const Real3& way);
    /// Keeps only the corners around the point nearest to nothing.
    void shrink();
    void keep_line(std::size_t a, std::size_t b);
    [[nodiscard]] float try_triangle(std::size_t a, std::size_t b, std::size_t c,
                                     std::array<float, 3>& parts) const;
    void shrink_tetrahedron();
    void settle();
    [[nodiscard]] Result result() const;

    std::array<Corner, 4> corners_{};
    std::size_t count_ = 0;
    Real3 nearest_;
    float best_ = 3.0e38F;
    bool is_inside_ = false;
};

}  // namespace vw::physics
