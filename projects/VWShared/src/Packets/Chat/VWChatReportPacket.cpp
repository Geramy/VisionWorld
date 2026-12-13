#include <VWShared/Packets/Chat/VWChatReportPacket.hpp>

#include <VWSchemas/chat/ChatReport_generated.h>
#include <VWShared/Packets/Chat/MessageWire.hpp>
#include <VWShared/Packets/Core/TablePayload.hpp>

#include <utility>
#include <vector>

namespace vw::packets {

std::optional<VWChatReportPacket> VWChatReportPacket::do_parse(ByteView payload) {
    const auto parsed = TablePayload<wire::ChatReport>::parse(payload);
    if (!parsed) {
        return std::nullopt;
    }
    const auto& row = parsed->table();
    if (row.messages()->size() > chat::Report::kMostMessages ||
        row.reason() < static_cast<std::uint8_t>(chat::ReportReason::Insults) ||
        row.reason() > static_cast<std::uint8_t>(chat::ReportReason::Behaviour)) {
        return std::nullopt;
    }
    chat::Report report{PersonId{row.person()}, chat::ReportReason{row.reason()}, {}, ThingId{row.thing()}};
    for (const auto* one : *row.messages()) {
        auto message = MessageWire::read(*one);
        if (!message) {
            return std::nullopt;
        }
        report.messages.push_back(*std::move(message));
    }
    return VWChatReportPacket{row.request(), std::move(report)};
}

void VWChatReportPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    std::vector<flatbuffers::Offset<wire::ChatMessage>> messages;
    for (const auto& message : report_.messages) {
        messages.push_back(MessageWire::write(builder, message));
    }
    const auto all = builder.CreateVector(messages);
    TablePayload<wire::ChatReport>::append(
        builder,
        wire::CreateChatReport(builder, request_, static_cast<std::uint64_t>(report_.person),
                               static_cast<std::uint8_t>(report_.reason), all,
                               static_cast<std::uint64_t>(report_.thing)),
        out);
}

}  // namespace vw::packets
