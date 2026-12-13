#include <VWClientCore/Body/DetailLevel.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

/// In view. Up to so few there is time to spare, and with so many there is none.
constexpr float kFew = 12.0F;
constexpr float kMany = 60.0F;
/// As fine as nobody sees a difference: from the third row on there is none between the
/// levels 1 and 2.
constexpr std::array<std::size_t, 3> kMostWithMany{6, 30, 100};

}  // namespace

DetailLimits DetailLimits::with_in_view(float people) {
    const auto fullness = std::clamp((people - kFew) / (kMany - kFew), 0.0F, 1.0F);
    DetailLimits limits;
    for (std::size_t level = 0; level < limits.most_people.size(); ++level) {
        const auto most = std::lerp(static_cast<float>(limits.most_people[level]),
                                    static_cast<float>(kMostWithMany[level]), fullness);
        limits.most_people[level] = static_cast<std::size_t>(std::lround(most));
    }
    return limits;
}

DetailLimits DetailLimits::times(float share) const {
    constexpr std::array<std::size_t, 3> kMost{20, 60, 256};
    auto limits = *this;
    for (std::size_t level = 0; level < kMost.size(); ++level) {
        const auto most = static_cast<float>(most_people[level]) * share;
        limits.most_people[level] = std::min(static_cast<std::size_t>(std::lround(most)), kMost[level]);
    }
    return limits;
}

DetailLevel::Number DetailLevel::at(float metres_away, std::size_t rank, const DetailLimits& limits) {
    for (Number level = 0; level < kUpToMetres.size(); ++level) {
        if (metres_away < kUpToMetres[level] && rank < limits.most_people[level]) {
            return level;
        }
    }
    return kUpToMetres.size();
}

DetailLevel::Number DetailLevel::next(Number last, float metres_away, std::size_t rank, const DetailLimits& limits) {
    constexpr float kClearly = 1.08F;
    constexpr std::size_t kClearlyFirst = 2;
    const auto finest = at(metres_away / kClearly, rank < kClearlyFirst ? 0 : rank - kClearlyFirst, limits);
    const auto coarsest = at(metres_away * kClearly, rank + kClearlyFirst, limits);
    // Coarser levels have larger numbers.
    return last < finest ? finest : last > coarsest ? coarsest : last;
}

}  // namespace vw::client
