#pragma once

#include <VWShared/Core/DeviceKey.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Land/Term.hpp>

#include <cstddef>

namespace vw::land {

/// A headset, and who used it last. It gives no rights: it only helps to see when a
/// suspended person comes back under a new name.
struct Device {
    using Key = DeviceKey;

    /// Each reinstall makes a new key, so the one not seen for longest has to go.
    static constexpr std::size_t kMaxPerPerson = 10;
    /// Seen again within this time, it is not worth writing down.
    static constexpr std::chrono::hours kWorthNoting{24};

    [[nodiscard]] const DeviceKey& key() const { return device; }
    [[nodiscard]] bool operator==(const Device&) const = default;

    DeviceKey device{};
    PersonId person{};
    Time last_seen;
};

}  // namespace vw::land
