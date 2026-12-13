#pragma once

#include <VWScanCore/Pack/PictureSpot.hpp>

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace vw::scan {

/// Lays pictures of different sizes beside each other on square pages. Each lies at a multiple
/// of its own sides, so it shares no compressed block and no halved point with a neighbour
/// until it is smaller than one block itself.
class PlaceBoard {
public:
    /// The sides of pages that PictureLibrary has shelves for.
    static constexpr std::uint32_t kSmallestPage = 128;
    static constexpr std::uint32_t kLargest = 1024;
    static constexpr std::uint32_t kSmallest = 64;

    struct Layout {
        /// In the order of the wishes.
        std::vector<PictureSpot> spots;
        /// The side of each page.
        std::vector<std::uint32_t> pages;

        /// All pages together, in points.
        [[nodiscard]] std::uint64_t area() const;
        /// How much of all pages shows a picture and not its edge or nothing.
        [[nodiscard]] double used_share() const;
    };

    [[nodiscard]] static Layout lay_out(std::span<const PictureWish> wishes);

private:
    struct Corner {
        std::uint32_t x;
        std::uint32_t y;
    };
    static constexpr std::uint32_t kCells = kLargest / kSmallest;

    explicit PlaceBoard(std::uint32_t side) : cells_(side / kSmallest) {}

    /// A page is only begun when at least the share `worth` of it can be filled.
    [[nodiscard]] static Layout lay_out(std::span<const PictureWish> wishes, double worth);
    /// Where it was put, in points. Nothing when there is no room.
    [[nodiscard]] std::optional<Corner> put(const PictureWish& wish);
    [[nodiscard]] bool is_free(Corner cell, std::uint32_t wide, std::uint32_t high) const;

    std::uint32_t cells_;
    /// One bit for each cell that is taken.
    std::array<std::uint16_t, kCells> rows_{};
};

}  // namespace vw::scan
