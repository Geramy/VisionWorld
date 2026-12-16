#include <VWShared/Core/OpenFileLimit.hpp>

#ifndef _WIN32
#include <sys/resource.h>
#endif

#include <algorithm>

namespace vw {

void OpenFileLimit::raise() {
#ifndef _WIN32
    // macOS refuses to set more than this, even when it reports no limit.
    constexpr rlim_t kMost = 10'240;
    rlimit limit{};
    if (getrlimit(RLIMIT_NOFILE, &limit) == 0 && limit.rlim_cur < kMost) {
        limit.rlim_cur = std::min(limit.rlim_max, kMost);
        setrlimit(RLIMIT_NOFILE, &limit);
    }
#endif
}

}  // namespace vw
