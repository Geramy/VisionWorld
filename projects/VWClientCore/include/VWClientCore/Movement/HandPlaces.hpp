#pragma once

#include <VWClientCore/Movement/HeldPinches.hpp>
#include <VWSchemas/common/Space_generated.h>

#include <optional>

namespace vw::client {

/// Where thumb and index finger of each hand meet, in metres in the player's room. Empty for
/// a hand that cannot be seen.
struct HandPlaces {
    /// False when the player does not allow it.
    bool is_tracking = false;
    std::optional<wire::Vec3> left{};
    std::optional<wire::Vec3> right{};

    /// Whose fingers pinch there. Unknown when that is not certain.
    [[nodiscard]] Hand hand_at(float x, float y, float z) const;
};

}  // namespace vw::client
