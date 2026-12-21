#include <VWShared/Core/OpenFileLimit.hpp>

#ifndef _WIN32
#include <sys/resource.h>
#endif

#include <algorithm>

namespace vw {

void OpenFileLimit::raise() {
#ifndef _WIN32
    rlimit limit{};
    if (getrlimit(RLIMIT_NOFILE, &limit) != 0) {
        return;
    }
#ifdef __APPLE__
    // macOS refuses to set more than this, even when it reports no limit.
    constexpr rlim_t kMost = 10'240;
    const rlim_t target = std::min(limit.rlim_max, kMost);
#else
    const rlim_t target = limit.rlim_max;
#endif
    if (limit.rlim_cur < target) {
        limit.rlim_cur = target;
        setrlimit(RLIMIT_NOFILE, &limit);
    }
#endif
}

}  // namespace vw
