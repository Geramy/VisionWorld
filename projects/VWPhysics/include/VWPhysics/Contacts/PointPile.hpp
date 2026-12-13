#pragma once

#include <VWPhysics/Contacts/Manifold.hpp>

#include <array>
#include <cstddef>
#include <cstdint>

namespace vw::physics {

/// Points found between two surfaces, more than are needed.
class PointPile {
public:
    /// Two different points with the same mark are the same corner seen twice.
    void add(const Real3& arm, float gap, std::uint32_t mark) {
        for (std::size_t i = 0; i < count_; ++i) {
            if (points_[i].mark == mark) {
                return;
            }
        }
        if (count_ < points_.size()) {
            points_[count_++] = {arm, gap, 0.0F, mark, 0.0F, 0.0F};
        }
    }

    void take(const PointPile& others) {
        for (std::size_t i = 0; i < others.count_; ++i) {
            add(others.points_[i].arm, others.points_[i].gap, others.points_[i].mark);
        }
    }

    [[nodiscard]] bool is_empty() const { return count_ == 0; }

    /// Writes the four that hold a thing best: the deepest, and those that span the largest
    /// area with it as seen along the normal.
    void reduce_into(Manifold& manifold) const;

private:
    std::array<TouchPoint, 32> points_{};
    std::size_t count_ = 0;
};

}  // namespace vw::physics
