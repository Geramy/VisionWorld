#include <VWShared/Core/FreedMemory.hpp>

#ifdef __linux__
#include <malloc.h>
#endif

namespace vw {

void FreedMemory::goes_back() {
#ifdef __linux__
    // Larger than anything that a step of the world asks for.
    constexpr int kLargeBytes = 256 * 1024;
    mallopt(M_MMAP_THRESHOLD, kLargeBytes);
#endif
}

}  // namespace vw
