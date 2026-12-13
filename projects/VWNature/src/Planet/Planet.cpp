#include <VWNature/Planet/Planet.hpp>

#include <cstdint>

namespace vw::nature {

Planet::Planet(std::span<const std::byte> plan_file)
    : mark_(PlanFile::mark(plan_file)), plan_(PlanFile::read(plan_file)), surface_(plan_) {}

double Planet::height(const globe::Vector& direction, double cell_metres) const {
    return surface_.height(direction, cell_metres);
}

std::vector<float> Planet::heights(const globe::PieceId& piece) const {
    constexpr auto kPoints = globe::PieceId::kCells + 1;
    std::vector<float> found;
    found.reserve(std::size_t{kPoints} * kPoints);
    const auto cell_metres = piece.cell_metres();
    for (std::uint32_t row = 0; row < kPoints; ++row) {
        for (std::uint32_t column = 0; column < kPoints; ++column) {
            const auto direction = piece.direction_at(column, row);
            found.push_back(static_cast<float>(height(direction, cell_metres)));
        }
    }
    return found;
}

double Planet::warmth(const globe::Vector& direction) const {
    return plan_.rings.around(direction).of(plan_.warmth);
}

double Planet::rain(const globe::Vector& direction) const {
    return plan_.rings.around(direction).of(plan_.rain);
}

}  // namespace vw::nature
