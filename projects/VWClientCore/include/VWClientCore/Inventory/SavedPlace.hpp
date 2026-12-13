#pragma once

#include <VWSchemas/inventory/PlaceMark_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>

#include <optional>

namespace vw::client {

/// What is in an item of the kind Place.
struct SavedPlace {
    /// Empty when it is no place.
    [[nodiscard]] static std::optional<wire::WorldPosition> in(ByteView content) {
        const auto mark = packets::StructPayload<wire::PlaceMark>::read_exact(content);
        return mark ? std::optional{mark->position()} : std::nullopt;
    }
};

}  // namespace vw::client
