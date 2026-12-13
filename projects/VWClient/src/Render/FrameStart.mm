#include <VWClient/Render/FrameStart.hpp>

#include <mach/mach_time.h>

#include <cstdint>

namespace vw::client {
namespace {

constexpr std::uint64_t kEarlierNanoseconds = 1'500'000;

std::uint64_t ticks_of(std::uint64_t nanoseconds) {
    static const auto base = [] {
        mach_timebase_info_data_t info{};
        mach_timebase_info(&info);
        return info;
    }();
    return nanoseconds * base.denom / base.numer;
}

}  // namespace

cp_time_t FrameStart::early(cp_frame_timing_t timing) {
    auto start = usual(timing);
    start.cp_mach_abs_time -= ticks_of(kEarlierNanoseconds);
    return start;
}

}  // namespace vw::client
