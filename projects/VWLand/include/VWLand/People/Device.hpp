#pragma once

#include <VWLand/People/DeviceKey.hpp>
#include <VWShared/Core/Ids.hpp>

#include <cstddef>

namespace vw::land {

/// A headset, and whose it is. A person may have several, so that losing one does
/// not lose their land.
struct Device {
    using Key = DeviceKey;

    static constexpr std::size_t kMaxPerPerson = 10;

    [[nodiscard]] const DeviceKey& key() const { return device; }
    [[nodiscard]] bool operator==(const Device&) const = default;

    DeviceKey device{};
    PersonId person{};
};

}  // namespace vw::land
