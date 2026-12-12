#pragma once

#include <VWSchemas/chat/ChatAudience_generated.h>
#include <VWShared/Chat/Audience.hpp>

#include <optional>
#include <utility>

namespace vw::packets {

/// An audience, as it travels in packets.
struct AudienceWire {
    using Written = std::pair<wire::ChatAudience, flatbuffers::Offset<void>>;

    [[nodiscard]] static Written write(flatbuffers::FlatBufferBuilder& builder,
                                       const chat::Audience& audience);

    /// `Table` has a field of the union ChatAudience. Empty for a kind that is not known.
    template <typename Table>
    [[nodiscard]] static std::optional<chat::Audience> read(const Table& table) {
        switch (table.audience_type()) {
            case wire::ChatAudience::ChatNearby:
                return chat::Nearby{};
            case wire::ChatAudience::ChatFriend:
                return PersonId{table.audience_as_ChatFriend()->person()};
            case wire::ChatAudience::ChatGroup:
                return GroupId{table.audience_as_ChatGroup()->group()};
            default:
                return std::nullopt;
        }
    }
};

}  // namespace vw::packets
