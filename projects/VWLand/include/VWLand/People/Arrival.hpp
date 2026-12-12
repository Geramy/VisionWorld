#pragma once

#include <VWShared/Core/DeviceKey.hpp>
#include <VWShared/Core/PersonKey.hpp>

#include <string>

namespace vw::land {

/// Someone who comes to the world and has proven both keys.
struct Arrival {
    PersonKey key;
    DeviceKey device{};
    /// What they call themselves. One that does not fit is not written down.
    std::string name;
};

}  // namespace vw::land
