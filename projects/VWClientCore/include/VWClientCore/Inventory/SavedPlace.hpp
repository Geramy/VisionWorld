#pragma once

#include <VWSchemas/common/Space_generated.h>
#include <VWShared/Core/Bytes.hpp>

#include <optional>

namespace vw::client {

/// What is in an item of the kind Place.
struct SavedPlace {
    /// Empty when it is no place. Also reads what was saved while the world was flat: it lies
    /// in the same city as before, wherever that came to lie on the planet.
    [[nodiscard]] static std::optional<wire::WorldPosition> in(ByteView content);
};

}  // namespace vw::client
