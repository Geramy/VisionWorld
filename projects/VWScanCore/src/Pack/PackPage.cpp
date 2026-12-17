#include <VWScanCore/Pack/PackPage.hpp>

#include "Shrink.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <utility>

namespace vw::scan {
namespace {

using Point = std::array<float, 4>;

float light_of(float shown) {
    return shown <= 0.04045F ? shown / 12.92F : std::pow((shown + 0.055F) / 1.055F, 2.4F);
}

float shown_of(float light) {
    return light <= 0.0031308F ? light * 12.92F : 1.055F * std::pow(light, 1 / 2.4F) - 0.055F;
}

std::uint8_t byte_of(float share) {
    return static_cast<std::uint8_t>(std::lround(std::clamp(share, 0.0F, 1.0F) * 255.0F));
}

void add(Point& sum, const Point& more, float weight) {
    for (std::size_t i = 0; i < sum.size(); ++i) {
        sum[i] += more[i] * weight;
    }
}

std::vector<Point> halved(const std::vector<Point>& points, std::uint32_t side) {
    const auto half = side / 2;
    std::vector<Point> smaller(std::size_t{half} * half);
    for (std::size_t y = 0; y < side; ++y) {
        for (std::size_t x = 0; x < side; ++x) {
            add(smaller[y / 2 * half + x / 2], points[y * side + x], 0.25F);
        }
    }
    return smaller;
}

}  // namespace

PackPage::PackPage(std::uint32_t side, bool is_color)
    : side_(side), is_color_(is_color), points_(std::size_t{side} * side) {}

PackPage::Point PackPage::taken(const std::array<std::uint8_t, 4>& stored, PictureKind kind) {
    Point point{};
    std::ranges::transform(stored, point.begin(), [](std::uint8_t value) { return static_cast<float>(value) / 255; });
    switch (kind) {
        case PictureKind::kSlope: return {point[0], point[0], point[0], point[1]};
        case PictureKind::kMixed: return {point[0], point[1], point[2], 1.0F};
        case PictureKind::kColor: break;
    }
    // A clear point has some colour too. It must not mix with those beside it.
    for (std::size_t i = 0; i < 3; ++i) {
        point[i] = light_of(point[i]) * point[3];
    }
    return point;
}

std::array<std::uint8_t, 4> PackPage::stored(const Point& point) const {
    if (!is_color_) {
        return {byte_of(point[0]), byte_of(point[1]), byte_of(point[2]), byte_of(point[3])};
    }
    const float solid = std::max(point[3], 1e-6F);
    return {byte_of(shown_of(point[0] / solid)), byte_of(shown_of(point[1] / solid)),
            byte_of(shown_of(point[2] / solid)), byte_of(point[3])};
}

void PackPage::paint(const Pixels& picture, PictureKind kind, const Cut& cut, const PictureSpot& spot) {
    const auto edge_x = spot.edge_x();
    const auto edge_y = spot.edge_y();
    const auto wide = spot.width - 2 * edge_x;
    const auto high = spot.height - 2 * edge_y;
    const Shrink columns{picture.width, double{cut.first[0]} * picture.width, double{cut.last[0]} * picture.width,
                         wide};
    const Shrink rows{picture.height, double{cut.first[1]} * picture.height, double{cut.last[1]} * picture.height,
                      high};
    const auto row_of = [&](std::uint32_t from) {
        std::vector<Point> made(wide);
        for (std::uint32_t x = 0; x < wide; ++x) {
            for (const auto& share : columns[x]) {
                add(made[x], taken(picture.points[std::size_t{from} * picture.width + share.from], kind), share.weight);
            }
        }
        return made;
    };
    std::vector<std::pair<std::uint32_t, std::vector<Point>>> ready;
    for (std::uint32_t y = 0; y < high; ++y) {
        std::erase_if(ready, [&](const auto& row) { return row.first < rows[y].front().from; });
        std::vector<Point> made(wide);
        for (const auto& share : rows[y]) {
            auto found = std::ranges::find(ready, share.from, &std::pair<std::uint32_t, std::vector<Point>>::first);
            if (found == ready.end()) {
                found = ready.insert(ready.end(), {share.from, row_of(share.from)});
            }
            for (std::uint32_t x = 0; x < wide; ++x) {
                add(made[x], found->second[x], share.weight);
            }
        }
        const auto first = y == 0 ? 0 : y + edge_y;
        const auto last = y + 1 == high ? spot.height : y + edge_y + 1;
        for (auto to = first; to < last; ++to) {
            for (std::uint32_t x = 0; x < spot.width; ++x) {
                const auto from = std::clamp(x, edge_x, edge_x + wide - 1) - edge_x;
                points_[std::size_t{spot.y + to} * side_ + spot.x + x] = made[from];
            }
        }
    }
}

std::vector<Pixels> PackPage::sizes() const {
    std::vector<Pixels> made;
    auto points = points_;
    for (auto side = side_; side > 0; side /= 2) {
        Pixels pixels{side, side, {}};
        pixels.points.reserve(points.size());
        std::ranges::transform(points, std::back_inserter(pixels.points),
                               [&](const Point& point) { return stored(point); });
        made.push_back(std::move(pixels));
        if (side > 1) {
            points = halved(points, side);
        }
    }
    return made;
}

}  // namespace vw::scan
