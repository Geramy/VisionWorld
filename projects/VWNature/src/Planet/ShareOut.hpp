#pragma once

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <thread>
#include <vector>

namespace vw::nature {

/// Calls `work` for each number below `count`, on as many threads as are useful.
template <typename Work>
void share_out(std::uint32_t count, const Work& work) {
    std::atomic<std::uint32_t> next = 0;
    const auto help = [&] {
        for (auto part = next++; part < count; part = next++) {
            work(part);
        }
    };
    std::vector<std::thread> helpers;
    for (auto i = 1U; i < std::clamp(std::thread::hardware_concurrency(), 1U, 8U); ++i) {
        helpers.emplace_back(help);
    }
    help();
    for (auto& helper : helpers) {
        helper.join();
    }
}

}  // namespace vw::nature
