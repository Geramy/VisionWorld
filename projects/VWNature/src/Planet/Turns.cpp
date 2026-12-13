#include <VWNature/Planet/Turns.hpp>

#include <algorithm>
#include <cmath>

namespace vw::nature::turns {
namespace {

constexpr double kRound = 6.283185307179586;

/// For at most an eighth of a turn.
double small_sine(double turn) {
    const auto angle = turn * kRound;
    const auto squared = angle * angle;
    auto sum = 1.0;
    for (auto last = 17.0; last > 1.0; last -= 2.0) {
        sum = 1.0 - squared / (last * (last - 1.0)) * sum;
    }
    return angle * sum;
}

double small_cosine(double turn) {
    const auto angle = turn * kRound;
    const auto squared = angle * angle;
    auto sum = 1.0;
    for (auto last = 18.0; last > 0.0; last -= 2.0) {
        sum = 1.0 - squared / (last * (last - 1.0)) * sum;
    }
    return sum;
}

/// For slopes from 0 to 1.
double small_turn(double slope) {
    // Half of the angle, twice.
    for (auto i = 0; i < 2; ++i) {
        slope = slope / (1.0 + std::sqrt(1.0 + slope * slope));
    }
    const auto squared = slope * slope;
    auto sum = 0.0;
    for (auto last = 23.0; last > 0.0; last -= 2.0) {
        sum = 1.0 / last - squared * sum;
    }
    return 4.0 * slope * sum / kRound;
}

}  // namespace

double sine(double turn) {
    const auto quarter = std::floor(turn * 4.0 + 0.5);
    const auto rest = turn - quarter / 4.0;
    switch (static_cast<int>(quarter) % 4) {
        case 0: return small_sine(rest);
        case 1: return small_cosine(rest);
        case 2: return -small_sine(rest);
        default: return -small_cosine(rest);
    }
}

double cosine(double turn) {
    return sine(turn < 0.75 ? turn + 0.25 : turn - 0.75);
}

double of(double up, double along) {
    const auto height = std::abs(up);
    const auto width = std::abs(along);
    const auto longer = std::max(height, width);
    if (!(longer > 0.0)) {
        return 0.0;
    }
    auto turn = small_turn(std::min(height, width) / longer);
    turn = height > width ? 0.25 - turn : turn;
    turn = along < 0.0 ? 0.5 - turn : turn;
    turn = up < 0.0 ? 1.0 - turn : turn;
    return turn < 1.0 ? turn : 0.0;
}

}  // namespace vw::nature::turns
