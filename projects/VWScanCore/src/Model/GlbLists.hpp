#pragma once

#include "GlbData.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

namespace vw::scan {

/// The long lists of numbers in a .glb file: points, directions and corners.
class GlbLists {
public:
    /// `data` must outlive this.
    explicit GlbLists(const GlbData& data) : data_(data) {}

    /// Stops when the list has entries of another length.
    template <std::size_t Parts>
    [[nodiscard]] std::vector<std::array<float, Parts>> floats(std::size_t accessor) const;
    [[nodiscard]] std::vector<float> scalars(std::size_t accessor) const;
    /// Red, green and blue, whether or not a fourth number follows.
    [[nodiscard]] std::vector<std::array<float, 3>> colors(std::size_t accessor) const;
    [[nodiscard]] std::vector<std::uint32_t> corners(std::size_t accessor) const;

private:
    struct Values {
        ByteView bytes;
        std::size_t stride = 0;
        std::size_t count = 0;
        std::size_t kind = 0;
        /// Whole numbers stand for parts of 1.
        bool is_share = false;
    };

    [[nodiscard]] Values values(std::size_t accessor, std::string_view type, std::size_t parts) const;
    [[nodiscard]] static float float_at(const Values& values, std::size_t at);

    const GlbData& data_;
};

}  // namespace vw::scan
