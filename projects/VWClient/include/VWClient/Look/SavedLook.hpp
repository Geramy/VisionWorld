#pragma once

#include <VWClientCore/Look/LookLink.hpp>

namespace vw::client {

/// The player's look as this device remembers it. Any thread may use it.
struct SavedLook {
    static KeptLook read();
    static void write(const KeptLook& kept);
};

}  // namespace vw::client
