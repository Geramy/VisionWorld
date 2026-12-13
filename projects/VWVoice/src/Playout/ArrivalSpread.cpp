#include <VWVoice/Playout/ArrivalSpread.hpp>

#include <algorithm>

namespace vw::voice {
namespace {

using std::chrono::milliseconds;

constexpr milliseconds kShortestWait{20};
constexpr milliseconds kLongestWait{200};
/// Until enough packets came to judge by.
constexpr milliseconds kFirstWait{40};
constexpr std::size_t kEnough = 10;
/// For the steps in which a device takes sound.
constexpr milliseconds kReserve{10};

}  // namespace

void ArrivalSpread::add(Duration lateness) {
    lateness_[count_ % kRemembered] = lateness;
    ++count_;
}

ArrivalSpread::Extent ArrivalSpread::extent() const {
    const auto known = std::min(count_, kRemembered);
    if (known == 0) {
        return {};
    }
    auto sorted = lateness_;
    const auto end = sorted.begin() + static_cast<std::ptrdiff_t>(known);
    const auto late = sorted.begin() + static_cast<std::ptrdiff_t>((known - 1) * 95 / 100);
    std::nth_element(sorted.begin(), late, end);
    return {*std::min_element(sorted.begin(), late + 1), *late};
}

ArrivalSpread::Duration ArrivalSpread::wait() const {
    const auto [earliest, usual_latest] = extent();
    const Duration seen = usual_latest - earliest + kReserve;
    return std::clamp<Duration>(count_ < kEnough ? std::max<Duration>(seen, kFirstWait) : seen,
                                kShortestWait, kLongestWait);
}

ArrivalSpread::Duration ArrivalSpread::play_at() const { return extent().earliest + wait(); }

}  // namespace vw::voice
