#pragma once

#include <VWNature/Planet/CodedCells.hpp>
#include <VWNature/Planet/Rings.hpp>

#include <cstdint>
#include <vector>

namespace vw::nature {

/// The heights of the plan with the deep sea drawn closer to land, so that small islands stay
/// when cells are blended. Level around the poles, where rings are small, so that it does not
/// matter from where somebody looks at a pole.
class EvenedHeights {
public:
    /// Keeps the heights, which must live as long.
    EvenedHeights(const Rings& rings, const CodedCells<std::uint16_t>& heights);

    [[nodiscard]] float operator[](std::uint32_t cell) const {
        if (cell < end_of_north_) {
            return north_;
        }
        return cell < begin_of_south_ ? numbers_[heights_.code(cell)] : south_;
    }
    /// Back to metres.
    [[nodiscard]] static double metres(double even);

private:
    const CodedCells<std::uint16_t>& heights_;
    /// By the code of the height.
    std::vector<float> numbers_;
    std::uint32_t end_of_north_;
    std::uint32_t begin_of_south_;
    float north_;
    float south_;
};

}  // namespace vw::nature
