#include <VWClientCore/Import/UnitGuess.hpp>

#include <cmath>
#include <limits>

namespace vw::client {

const UnitGuess::Unit& UnitGuess::of(float longest_side) {
    const auto* best = &kUnits.front();
    auto least = std::numeric_limits<float>::max();
    for (const auto& unit : kUnits) {
        // How many times too large or too small, both alike.
        const auto off = std::abs(std::log(longest_side * unit.metres));
        if (unit.name != "inches" && off < least) {
            least = off;
            best = &unit;
        }
    }
    return *best;
}

}  // namespace vw::client
