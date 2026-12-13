#pragma once

#include <atomic>
#include <cstdint>

namespace vw::client {

/// Pictures ask for many settings and the system is slow to answer, so it is asked again only
/// after some setting has changed. Any thread may ask.
class WatchedSetting {
public:
    /// What `Read` says about a setting.
    template <auto Read>
    [[nodiscard]] static auto now() {
        static std::atomic<std::uint64_t> seen{changes()};
        static std::atomic value{Read()};
        const auto count = changes();
        if (seen.load(std::memory_order_acquire) != count) {
            value.store(Read(), std::memory_order_relaxed);
            seen.store(count, std::memory_order_release);
        }
        return value.load(std::memory_order_relaxed);
    }

private:
    /// How often any setting of the app has changed.
    [[nodiscard]] static std::uint64_t changes();
};

}  // namespace vw::client
