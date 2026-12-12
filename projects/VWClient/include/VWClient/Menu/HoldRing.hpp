#pragma once

#include <VWClientCore/Movement/Ray.hpp>

#include <optional>

namespace vw::client {

/// The ring that fills while the player pinches and holds. It hangs where they look
/// and not at their hand, because that place belongs to the system's own controls.
struct HoldRing {
    /// From 0, when nothing is drawn, to 1.
    float progress = 0.0F;
    /// In the player's room. Without it the ring is in the middle of the view.
    std::optional<Ray> ray;
};

}  // namespace vw::client
