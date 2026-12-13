#include <VWClient/Debug/MemoryUse.hpp>

#import <Metal/Metal.h>

#include <TargetConditionals.h>
#include <mach/mach.h>
#include <malloc/malloc.h>
#if !TARGET_OS_OSX
#include <os/proc.h>
#endif

#include <format>

namespace vw::client {

MemoryUse MemoryUse::now() {
    MemoryUse use;
    task_vm_info_data_t info{};
    mach_msg_type_number_t count = TASK_VM_INFO_COUNT;
    if (task_info(mach_task_self(), TASK_VM_INFO, reinterpret_cast<task_info_t>(&info), &count) == KERN_SUCCESS) {
        use.program = info.phys_footprint;
        use.most = static_cast<std::uint64_t>(info.ledger_phys_footprint_peak);
    }
    use.graphics = MTLCreateSystemDefaultDevice().currentAllocatedSize;
#if !TARGET_OS_OSX
    use.left = os_proc_available_memory();
#endif
    return use;
}

std::string MemoryUse::in_words() const {
    constexpr auto kMegabyte = std::uint64_t{1'000'000};
    auto words = std::format("Memory: {} MB, at most {} MB so far, {} MB of it for graphics", program / kMegabyte,
                             most / kMegabyte, graphics / kMegabyte);
    if (left > 0) {
        words += std::format(", {} MB more allowed", left / kMegabyte);
    }
    return words;
}

void MemoryUse::give_back() {
    malloc_zone_pressure_relief(nullptr, 0);
}

}  // namespace vw::client
