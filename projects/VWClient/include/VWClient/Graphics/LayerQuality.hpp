#pragma once

#include <VWClientCore/Graphics/GraphicsKind.hpp>

namespace vw::client {

/// How sharply the headset draws, from 0 to 1, where the system has a value of its own.
class LayerQuality {
public:
    /// Remembers what the system does by itself. Any thread may call it.
    static void learn_usual(float usual);
    [[nodiscard]] static float of(GraphicsStep step);
};

}  // namespace vw::client
