#include <VWNexusNet/App/CoreFile.hpp>

#include <sys/resource.h>
#ifdef __linux__
#include <sys/prctl.h>
#endif

#include <stdexcept>

namespace vw::nexus {

void CoreFile::forbid() {
    const rlimit none{};
    auto is_forbidden = ::setrlimit(RLIMIT_CORE, &none) == 0;
#ifdef __linux__
    // The limit does not count where the system hands the memory to a program.
    is_forbidden = ::prctl(PR_SET_DUMPABLE, 0, 0, 0, 0) == 0 && is_forbidden;
#endif
    if (!is_forbidden) {
        throw std::runtime_error("cannot keep the memory out of core files");
    }
}

}  // namespace vw::nexus
