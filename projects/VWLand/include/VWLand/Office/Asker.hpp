#pragma once

#include <VWShared/Core/DeviceKey.hpp>
#include <VWShared/Core/Ids.hpp>

#include <optional>

namespace vw::land {

/// Whose request it is, and from which headset if that is known.
struct Asker {
    Asker(PersonId by) : person(by) {}
    Asker(PersonId by, const std::optional<DeviceKey>& on) : person(by), device(on) {}

    PersonId person;
    std::optional<DeviceKey> device;
};

}  // namespace vw::land
