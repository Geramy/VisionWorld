#pragma once

#include <VWScanCore/Pack/PictureSpot.hpp>
#include <VWScanCore/Pack/Pixels.hpp>

#include <array>
#include <cstdint>
#include <vector>

namespace vw::scan {

/// What the numbers of a picture mean.
enum class PictureKind : std::uint8_t {
    kColor,
    /// A direction in red and green, as in most files. On the page the first is in red, green
    /// and blue and the second in how solid it is, which compressed pictures keep best.
    kSlope,
    /// Roughness, shade and share of metal in red, green and blue.
    kMixed,
};

/// One square page of a pack, on which several pictures are painted.
class PackPage {
public:
    /// The part of a picture that is used, in shares of it.
    struct Cut {
        std::array<float, 2> first{0.0F, 0.0F};
        std::array<float, 2> last{1.0F, 1.0F};

        bool operator==(const Cut&) const = default;
    };

    /// Colours have pages of their own, as they are stored in another way.
    PackPage(std::uint32_t side, bool is_color);

    /// Makes it as large as its place and repeats its rim on the edge around it.
    void paint(const Pixels& picture, PictureKind kind, const Cut& cut, const PictureSpot& spot);

    /// The page and all its halved sizes, down to one point.
    [[nodiscard]] std::vector<Pixels> sizes() const;

private:
    using Point = std::array<float, 4>;

    [[nodiscard]] static Point taken(const std::array<std::uint8_t, 4>& stored, PictureKind kind);
    [[nodiscard]] std::array<std::uint8_t, 4> stored(const Point& point) const;

    std::uint32_t side_;
    bool is_color_;
    /// On a page of colours amounts of light, each times how solid it is.
    std::vector<Point> points_;
};

}  // namespace vw::scan
