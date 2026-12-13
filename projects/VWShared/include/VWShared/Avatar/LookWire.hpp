#pragma once

#include <VWSchemas/looks/Look_generated.h>
#include <VWShared/Avatar/AvatarLook.hpp>
#include <VWShared/Core/Bytes.hpp>

#include <optional>

namespace vw::avatar {

/// A look as it is sent and stored.
struct LookWire {
    static flatbuffers::Offset<wire::Look> write(flatbuffers::FlatBufferBuilder& builder,
                                                 const AvatarLook& look);
    /// Empty unless every value in it is allowed.
    static std::optional<AvatarLook> read(const wire::Look& look);

    static ByteBuffer to_bytes(const AvatarLook& look);
    static std::optional<AvatarLook> from_bytes(ByteView bytes);
};

}  // namespace vw::avatar
