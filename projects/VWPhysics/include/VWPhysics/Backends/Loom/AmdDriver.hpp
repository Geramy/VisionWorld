#pragma once

#include <VWPhysics/Backends/Loom/IChip.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>

namespace vw::physics {

/// What both AMD chips have in common. It uses AMD's own library when the machine has one,
/// and needs nothing of it to be built. See IChip for what each call does.
class AmdDriver {
public:
    AmdDriver(std::string folder, std::string chip);
    ~AmdDriver();
    AmdDriver(const AmdDriver&) = delete;
    AmdDriver& operator=(const AmdDriver&) = delete;

    [[nodiscard]] bool is_ready() const;
    [[nodiscard]] ChipMemory take(std::size_t bytes, MemoryUse use);
    void give_back(const ChipMemory& memory);
    [[nodiscard]] KernelId load(std::string_view name);
    void launch(KernelId kernel, std::span<const ChipMemory> memory, const Workgroups& groups,
                Order order);
    void send();
    [[nodiscard]] bool finish();
    [[nodiscard]] bool is_idle() const;
    [[nodiscard]] double milliseconds() const;

private:
    struct Inside;
    std::unique_ptr<Inside> inside_;
};

}  // namespace vw::physics
