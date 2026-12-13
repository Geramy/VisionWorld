#pragma once

#include <VWNature/Planet/Rings.hpp>
#include <VWShared/Globe/Vector.hpp>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace vw::planet_maker {

/// The cells of the planet with their places and neighbours at hand.
class RingNet {
public:
    static constexpr std::size_t kMostNeighbours = 12;

    explicit RingNet(std::uint32_t quarter);

    [[nodiscard]] const nature::Rings& rings() const { return rings_; }
    [[nodiscard]] std::uint32_t cells() const { return rings_.cells(); }
    /// How wide a cell is.
    [[nodiscard]] double metres() const { return metres_; }

    [[nodiscard]] const globe::Vector& direction_of(std::uint32_t cell) const {
        return directions_[cell];
    }
    [[nodiscard]] std::uint32_t cell_at(const globe::Vector& direction) const;

    /// All cells that touch this one.
    [[nodiscard]] std::span<const std::uint32_t> beside(std::uint32_t cell) const {
        return {&beside_[cell * kMostNeighbours], counts_[cell]};
    }

private:
    void find_neighbours(std::uint32_t ring);

    nature::Rings rings_;
    double metres_;
    std::vector<globe::Vector> directions_;
    std::vector<std::uint32_t> beside_;
    std::vector<std::uint8_t> counts_;
};

}  // namespace vw::planet_maker
