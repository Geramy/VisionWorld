#pragma once

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <thread>
#include <vector>

namespace vw::planet_maker {

/// Calls `act` for every number below `count` on several threads, in any order. Each call
/// may change only what belongs to its number, or the planet would differ from run to run.
template <typename Act>
void for_each(std::uint32_t count, const Act& act) {
    constexpr std::uint32_t kAtOnce = 2'048;
    const auto threads = std::max(2U, std::thread::hardware_concurrency() / 2);
    std::atomic<std::uint32_t> next = 0;
    std::vector<std::thread> workers;
    for (auto i = 0U; i < threads; ++i) {
        workers.emplace_back([&] {
            for (auto first = next.fetch_add(kAtOnce); first < count; first = next.fetch_add(kAtOnce)) {
                for (auto number = first; number < std::min(count, first + kAtOnce); ++number) {
                    act(number);
                }
            }
        });
    }
    for (auto& worker : workers) {
        worker.join();
    }
}

}  // namespace vw::planet_maker
