#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace vw::scan {

/// Which points of a row a point of a smaller or larger row is made of.
class Shrink {
public:
    struct Share {
        std::uint32_t from;
        float weight;
    };

    /// `first` and `last` are the part of the `from` points that becomes `to` points.
    Shrink(std::uint32_t from, double first, double last, std::uint32_t to) : shares_(to) {
        const double step = (last - first) / to;
        const auto lowest = std::clamp<std::int64_t>(std::llround(std::floor(first)), 0, std::int64_t{from} - 1);
        const auto highest = std::clamp<std::int64_t>(std::llround(std::ceil(last)) - 1, lowest, std::int64_t{from} - 1);
        // Never narrower than a point, so that a larger picture is smooth.
        const double reach = std::max(std::abs(step), 1.0) / 2;
        for (std::uint32_t i = 0; i < to; ++i) {
            const double middle = first + (i + 0.5) * step;
            const auto low = static_cast<std::int64_t>(std::floor(middle - reach));
            const auto high = static_cast<std::int64_t>(std::ceil(middle + reach));
            for (auto at = low; at < high; ++at) {
                const auto point = static_cast<double>(at);
                const double covered = std::min(point + 1, middle + reach) - std::max(point, middle - reach);
                if (covered > 0) {
                    const auto inside = std::clamp(at, lowest, highest);
                    shares_[i].push_back(
                        {static_cast<std::uint32_t>(inside), static_cast<float>(covered / (2 * reach))});
                }
            }
        }
    }

    [[nodiscard]] const std::vector<Share>& operator[](std::uint32_t number) const { return shares_[number]; }

private:
    std::vector<std::vector<Share>> shares_;
};

}  // namespace vw::scan
