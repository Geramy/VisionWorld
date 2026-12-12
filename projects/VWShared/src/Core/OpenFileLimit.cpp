#include <VWShared/Core/OpenFileLimit.hpp>

#include <sys/resource.h>

#include <algorithm>

namespace vw {

void OpenFileLimit::raise() {
    // macOS refuses to set more than this, even when it reports no limit.
    constexpr rlim_t kMost = 10'240;
    rlimit limit{};
    if (getrlimit(RLIMIT_NOFILE, &limit) == 0 && limit.rlim_cur < kMost) {
        limit.rlim_cur = std::min(limit.rlim_max, kMost);
        setrlimit(RLIMIT_NOFILE, &limit);
    }
}

}  // namespace vw
