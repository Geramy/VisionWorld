#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace vw::server {

/// The eight cells around a cell of a grid, the four nearest first.
class Neighbours {
public:
    static constexpr std::size_t kCount = 8;
    static constexpr float kDiagonal = 1.41421356F;

    explicit Neighbours(std::size_t side) {
        const auto row = static_cast<std::int32_t>(side);
        steps_ = {1, -1, row, -row, row + 1, row - 1, 1 - row, -row - 1};
    }

    /// Only for cells that are not at the edge.
    [[nodiscard]] std::uint32_t of(std::uint32_t cell, std::size_t way) const {
        return static_cast<std::uint32_t>(static_cast<std::int32_t>(cell) + steps_[way]);
    }

    /// In cells, between two that touch.
    [[nodiscard]] float distance(std::uint32_t from, std::uint32_t to) const {
        const auto step = static_cast<std::int32_t>(to) - static_cast<std::int32_t>(from);
        const auto is_near = step == 1 || step == -1 || step == steps_[2] || step == steps_[3];
        return is_near ? 1.0F : kDiagonal;
    }

private:
    std::array<std::int32_t, kCount> steps_;
};

}  // namespace vw::server
