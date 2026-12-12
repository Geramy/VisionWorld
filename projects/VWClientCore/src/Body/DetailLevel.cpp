#include <VWClientCore/Body/DetailLevel.hpp>

namespace vw::client {

DetailLevel::Number DetailLevel::at(float metres_away, std::size_t rank) {
    for (Number level = 0; level < kBands.size(); ++level) {
        if (metres_away < kBands[level].up_to_metres && rank < kBands[level].most_people) {
            return level;
        }
    }
    return kBands.size();
}

DetailLevel::Number DetailLevel::next(Number last, float metres_away, std::size_t rank) {
    constexpr float kClearly = 1.08F;
    constexpr std::size_t kClearlyFirst = 2;
    const auto finest = at(metres_away / kClearly, rank < kClearlyFirst ? 0 : rank - kClearlyFirst);
    const auto coarsest = at(metres_away * kClearly, rank + kClearlyFirst);
    // Coarser levels have larger numbers.
    return last < finest ? finest : last > coarsest ? coarsest : last;
}

}  // namespace vw::client
