#pragma once

#include <VWPhysics/Core/Real3.hpp>
#include <VWPhysics/Registry/IGround.hpp>
#include <VWShared/Globe/Place.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace vw::physics {

/// The land of one window, as the app draws it.
struct GroundPatch {
    GroundWindow window;
    globe::Place origin;
    /// Metres from the origin, row after row.
    std::array<Real3, GroundWindow::kCorners> corners{};
    /// Out of the planet at the origin.
    Real3 up;
    /// Turn a way from the origin into columns and rows. The squares lean, but by so much the
    /// same all over a patch that this is never a hundredth of a cell off.
    Real3 columns_per_metre;
    Real3 rows_per_metre;
    /// The highest corner above the origin, along `up`.
    float highest = 0.0F;
    bool is_known = false;
    /// Seen from above, the rows lead on against the clock from the columns.
    bool turns_left = true;

    [[nodiscard]] const Real3& corner(std::uint32_t column, std::uint32_t row) const {
        return corners[std::size_t{row} * GroundWindow::kPoints + column];
    }

    /// Without heights the patch is one where things wait.
    [[nodiscard]] static GroundPatch of(const GroundWindow& window, std::span<const float> heights,
                                        bool is_known);
};

}  // namespace vw::physics
