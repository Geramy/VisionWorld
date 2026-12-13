#include <VWNature/Planet/EvenedHeights.hpp>

#include <cmath>

namespace vw::nature {
namespace {

constexpr auto kSeaDrawnIn = 8.0;

std::vector<float> evened(const std::vector<float>& heights) {
    std::vector<float> numbers;
    numbers.reserve(heights.size());
    for (const auto height : heights) {
        const auto metres = static_cast<double>(height);
        numbers.push_back(static_cast<float>(metres > 0.0 ? metres : -kSeaDrawnIn * std::sqrt(-metres)));
    }
    return numbers;
}

}  // namespace

EvenedHeights::EvenedHeights(const Rings& rings, const CodedCells<std::uint16_t>& heights)
    : heights_(heights),
      numbers_(evened(heights.numbers())),
      end_of_north_(rings.first(2)),
      begin_of_south_(rings.first(rings.count() - 2)),
      north_(numbers_[heights.code(0)]),
      south_(numbers_[heights.code(begin_of_south_)]) {}

double EvenedHeights::metres(double even) {
    return even > 0.0 ? even : -(even / kSeaDrawnIn) * (even / kSeaDrawnIn);
}

}  // namespace vw::nature
