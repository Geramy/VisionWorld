#include <VWClient/Debug/StackUse.hpp>

#include <pthread.h>
#include <sys/mman.h>
#include <unistd.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <format>
#include <vector>

namespace vw::client {

std::string StackUse::in_words() {
    const auto size = pthread_get_stacksize_np(pthread_self());
    const auto page = static_cast<std::size_t>(getpagesize());
    const auto top = reinterpret_cast<std::uintptr_t>(pthread_get_stackaddr_np(pthread_self()));
    // The system tells of whole pages, also of the one that the stack shares at its top.
    const auto low = (top - size + page - 1) / page * page;
    std::vector<char> pages((top - low + page - 1) / page);
    if (mincore(reinterpret_cast<const void*>(low), top - low, pages.data()) != 0) {
        return "Stack: unknown";
    }
    // Nobody has touched a page that is neither in memory nor put away.
    const auto deepest = std::ranges::find_if(
        pages, [](char state) { return (state & (MINCORE_INCORE | MINCORE_PAGED_OUT)) != 0; });
    const auto untouched = static_cast<std::size_t>(deepest - pages.begin()) * page;
    return std::format("Stack: at most {} of {} KB used", (top - low - untouched) / 1024,
                       size / 1024);
}

}  // namespace vw::client
