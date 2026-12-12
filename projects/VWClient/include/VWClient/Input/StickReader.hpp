#pragma once

#include <VWClientCore/Movement/StickControls.hpp>

namespace vw::client {

/// Reads the game controller that was used last, if there is one.
class StickReader {
public:
    [[nodiscard]] static Sticks read();
};

}  // namespace vw::client
