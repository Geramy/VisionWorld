#include <VWScanCore/Pack/PlaceBoard.hpp>

#include <algorithm>
#include <functional>
#include <numeric>
#include <utility>

namespace vw::scan {
namespace {

std::uint64_t area_of(const PictureWish& wish) {
    return std::uint64_t{wish.width} * wish.height;
}

/// Every second bit of a number: the way through a square that fills each quarter before the next.
std::uint32_t every_second_bit(std::uint32_t number) {
    std::uint32_t found = 0;
    for (std::uint32_t bit = 0; bit < 4; ++bit) {
        found |= ((number >> (2 * bit)) & 1U) << bit;
    }
    return found;
}

std::uint32_t page_for(std::uint64_t open_area, std::uint32_t longest, double worth) {
    const auto smallest = std::max(longest, PlaceBoard::kSmallestPage);
    for (auto side = PlaceBoard::kLargest; side > smallest; side /= 2) {
        if (static_cast<double>(open_area) >= worth * side * side) {
            return side;
        }
    }
    return smallest;
}

}  // namespace

double PlaceBoard::Layout::used_share() const {
    double used = 0;
    for (const auto& spot : spots) {
        used += double{1} * (spot.width - 2 * spot.edge_x()) * (spot.height - 2 * spot.edge_y());
    }
    return pages.empty() ? 0 : used / static_cast<double>(area());
}

std::uint64_t PlaceBoard::Layout::area() const {
    return std::accumulate(pages.begin(), pages.end(), std::uint64_t{0}, [](std::uint64_t sum, std::uint64_t side) {
        return sum + side * side;
    });
}

bool PlaceBoard::is_free(Corner cell, std::uint32_t wide, std::uint32_t high) const {
    const auto mask = static_cast<std::uint32_t>(((1U << wide) - 1U) << cell.x);
    return std::all_of(rows_.begin() + cell.y, rows_.begin() + cell.y + high,
                       [&](std::uint16_t row) { return (row & mask) == 0; });
}

std::optional<PlaceBoard::Corner> PlaceBoard::put(const PictureWish& wish) {
    const auto wide = wish.width / kSmallest;
    const auto high = wish.height / kSmallest;
    for (std::uint32_t step = 0; step < cells_ * cells_; ++step) {
        const Corner cell{every_second_bit(step), every_second_bit(step >> 1U)};
        if (cell.x % wide != 0 || cell.y % high != 0 || cell.x + wide > cells_ || cell.y + high > cells_ ||
            !is_free(cell, wide, high)) {
            continue;
        }
        for (auto row = cell.y; row < cell.y + high; ++row) {
            rows_[row] = static_cast<std::uint16_t>(rows_[row] | (((1U << wide) - 1U) << cell.x));
        }
        return Corner{cell.x * kSmallest, cell.y * kSmallest};
    }
    return std::nullopt;
}

PlaceBoard::Layout PlaceBoard::lay_out(std::span<const PictureWish> wishes) {
    // Every page is a file to ask for, which is worth some wasted points.
    constexpr std::uint64_t kPriceOfAPage = 256 * 256;
    const auto price = [](const Layout& layout) { return layout.area() + layout.pages.size() * kPriceOfAPage; };
    return std::min({lay_out(wishes, 0.5), lay_out(wishes, 0.75), lay_out(wishes, 1.0)},
                    [&](const Layout& one, const Layout& other) { return price(one) < price(other); });
}

PlaceBoard::Layout PlaceBoard::lay_out(std::span<const PictureWish> wishes, double worth) {
    Layout layout;
    layout.spots.resize(wishes.size());
    const auto lay_alone = [&](std::size_t number) {
        const auto side = std::max({wishes[number].width, wishes[number].height, kSmallestPage});
        layout.spots[number] = {.page = layout.pages.size(), .width = side, .height = side, .is_whole = true};
        layout.pages.push_back(side);
    };
    std::vector<std::size_t> open;
    for (std::size_t number = 0; number < wishes.size(); ++number) {
        if (wishes[number].repeats || std::max(wishes[number].width, wishes[number].height) >= kLargest) {
            lay_alone(number);
        } else {
            open.push_back(number);
        }
    }
    std::ranges::stable_sort(open, std::greater{}, [&](std::size_t number) {
        return std::pair{std::max(wishes[number].width, wishes[number].height), area_of(wishes[number])};
    });
    while (open.size() > 1) {
        std::uint64_t area = 0;
        std::uint32_t longest = 0;
        for (const auto number : open) {
            area += area_of(wishes[number]);
            longest = std::max({longest, wishes[number].width, wishes[number].height});
        }
        const auto side = page_for(area, longest, worth);
        PlaceBoard board{side};
        std::vector<std::size_t> later;
        std::vector<std::size_t> here;
        for (const auto number : open) {
            if (const auto corner = board.put(wishes[number])) {
                layout.spots[number] = {layout.pages.size(),  corner->x, corner->y, wishes[number].width,
                                        wishes[number].height, false};
                here.push_back(number);
            } else {
                later.push_back(number);
            }
        }
        if (here.size() == 1) {
            lay_alone(here.front());
        } else {
            layout.pages.push_back(side);
        }
        open = std::move(later);
    }
    for (const auto number : open) {
        lay_alone(number);
    }
    return layout;
}

}  // namespace vw::scan
