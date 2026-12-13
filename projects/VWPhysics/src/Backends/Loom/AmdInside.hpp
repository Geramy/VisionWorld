#pragma once

#include "Hsa.hpp"

#include <VWPhysics/Backends/Loom/AmdDriver.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace vw::physics {

/// The connection of AmdDriver to one chip.
struct AmdDriver::Inside {
    /// A queue of the chip takes so many launches.
    static constexpr std::uint32_t kMostLaunches = 8192;
    /// So many arrays can go to one kernel.
    static constexpr std::size_t kMostMemory = 24;
    using Arguments = std::array<std::uint64_t, kMostMemory>;

    struct Kernel {
        std::uint64_t object = 0;
        std::uint32_t group_bytes = 0;
        std::uint32_t private_bytes = 0;
    };

    std::string folder;
    std::string chip;
    Hsa hsa{};
    Hsa::Handle processor;
    Hsa::Handle agent;
    Hsa::Handle shared_pool;
    Hsa::Handle own_pool;
    Hsa::Queue* queue = nullptr;
    Hsa::HdpFlush flush{};
    std::uint64_t next = 0;
    std::uint64_t first = 0;
    Arguments* arguments = nullptr;
    std::vector<Kernel> kernels;
    /// The programs, which AMD's library goes on reading.
    std::vector<std::vector<char>> codes;
    /// 1 while work runs, of the first and the last launch.
    Hsa::Handle began;
    Hsa::Handle ended;
    double milliseconds_per_tick = 0.0;
    bool is_single = false;
    bool has_failed = false;
    bool is_ready = false;

    [[nodiscard]] bool open();
    [[nodiscard]] bool find_agents();
    [[nodiscard]] Hsa::Handle pool_of(Hsa::Handle owner, std::uint32_t kind) const;
    [[nodiscard]] void* take(Hsa::Handle pool, std::size_t bytes) const;
    [[nodiscard]] Hsa::Packet& packet(std::uint64_t i) const {
        return static_cast<Hsa::Packet*>(queue->packets)[i & (queue->size - 1)];
    }
};

}  // namespace vw::physics
