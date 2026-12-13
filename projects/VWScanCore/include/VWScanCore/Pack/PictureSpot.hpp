#pragma once

#include <cstddef>
#include <cstdint>

namespace vw::scan {

/// How large a picture should be in a pack, in points. Both sides are powers of two from
/// PlaceBoard::kSmallest to PlaceBoard::kLargest.
struct PictureWish {
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    /// It is laid side by side with itself, so nothing else can be beside it.
    bool repeats = false;

    bool operator==(const PictureWish&) const = default;
};

/// Where it lies.
struct PictureSpot {
    std::size_t page = 0;
    std::uint32_t x = 0;
    std::uint32_t y = 0;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    /// It has the page for itself. Only then it has no edge, and may repeat.
    bool is_whole = false;

    /// What is free on each side and repeats the rim of the picture.
    static constexpr std::uint32_t kEdgeShare = 32;

    [[nodiscard]] std::uint32_t edge_x() const { return is_whole ? 0 : width / kEdgeShare; }
    [[nodiscard]] std::uint32_t edge_y() const { return is_whole ? 0 : height / kEdgeShare; }
};

}  // namespace vw::scan
