#pragma once

#include <VWSchemas/chat/ChatMessage_generated.h>
#include <VWShared/Chat/Message.hpp>

#include <optional>

namespace vw::packets {

/// A received message, as it travels in packets.
struct MessageWire {
    [[nodiscard]] static flatbuffers::Offset<wire::ChatMessage> write(
        flatbuffers::FlatBufferBuilder& builder, const chat::Message& message);

    /// Empty when the text is not as the server makes it.
    [[nodiscard]] static std::optional<chat::Message> read(const wire::ChatMessage& row);
};

}  // namespace vw::packets
