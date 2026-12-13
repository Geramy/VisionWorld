#include <VWNature/Planet/WindingMap.hpp>

#include <VWShared/Globe/Ball.hpp>

#include <cstdint>

namespace vw::nature {

globe::Vector WindingMap::wind(const globe::Vector& direction) const {
    constexpr auto kLongest = 1'500.0;
    constexpr auto kMetres = 120.0;
    constexpr std::uint64_t kLayer = 1'400;
    const auto point = direction * (globe::Ball::kRadiusMetres / kLongest);
    return globe::Vector{noise_.waves(point, 2, 0.5, kLayer), noise_.waves(point, 2, 0.5, kLayer + 10),
                         noise_.waves(point, 2, 0.5, kLayer + 20)} *
           (kMetres / globe::Ball::kRadiusMetres);
}

globe::Vector WindingMap::direction_at(double x, double z, const globe::Vector& beside) const {
    const auto flat = flat_.direction_at(x, z);
    auto direction = (flat - wind(beside)).normalized();
    for (auto i = 0; i < 4; ++i) {
        const auto place = flat_.place_of(direction + wind(direction));
        direction = (direction + flat - flat_.direction_at(place.x, place.z)).normalized();
    }
    return direction;
}

Grid<globe::Vector> WindingMap::directions(double x, double z, std::size_t side, double metres) const {
    // The bends are so wide that every second point will do.
    Grid<globe::Vector> found{side};
    const auto step = [side](std::size_t i) { return i + 2 < side ? i + 2 : i + 1; };
    const auto is_between = [side](std::size_t i) { return i % 2 == 1 && i + 1 < side; };
    auto row_begins = direction_at(x, z, flat_.direction_at(x, z));
    for (std::size_t row = 0; row < side; row = step(row)) {
        const auto there = z + static_cast<double>(row) * metres;
        row_begins = direction_at(x, there, row_begins);
        auto before = row_begins;
        auto beside = row_begins;
        for (std::size_t column = 0; column < side; column = step(column)) {
            const auto here = direction_at(x + static_cast<double>(column) * metres, there, beside + (beside - before));
            before = beside;
            beside = here;
            found[found.index(column, row)] = here;
        }
    }
    const auto fill = [&](std::size_t cell, std::size_t place, std::size_t apart) {
        const auto between = found[cell - apart] + found[cell + apart];
        const auto has_outer = place >= 3 && place + 3 < side;
        found[cell] = (has_outer ? between * 9.0 - (found[cell - 3 * apart] + found[cell + 3 * apart]) : between).normalized();
    };
    for (std::size_t row = 0; row < side; row = step(row)) {
        for (std::size_t column = 1; is_between(column); column += 2) {
            fill(found.index(column, row), column, 1);
        }
    }
    for (std::size_t row = 1; is_between(row); row += 2) {
        for (std::size_t column = 0; column < side; ++column) {
            fill(found.index(column, row), row, side);
        }
    }
    return found;
}

}  // namespace vw::nature
