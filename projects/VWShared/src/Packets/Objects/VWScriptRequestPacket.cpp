#include <VWShared/Packets/Objects/VWScriptRequestPacket.hpp>

#include <VWSchemas/objects/ScriptRequest_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>

namespace vw::packets {

std::optional<VWScriptRequestPacket> VWScriptRequestPacket::do_parse(ByteView payload) {
    const auto parsed = TablePayload<wire::ScriptRequest>::parse(payload);
    if (!parsed) { return std::nullopt; }
    const auto& t = parsed->table();
    const auto action = static_cast<things::ScriptAction>(t.action());
    if (!things::is_valid(action)) { return std::nullopt; }

    things::ScriptRequest body{};
    body.thing = ThingId{t.thing()};
    body.action = action;
    if (t.source() != nullptr) {
        if (t.source()->size() > things::kMaxScriptBytes) { return std::nullopt; }
        body.source.assign(t.source()->c_str(), t.source()->size());
    }
    if (t.prompt() != nullptr) {
        if (t.prompt()->size() > things::kMaxScriptPromptBytes) { return std::nullopt; }
        body.prompt.assign(t.prompt()->c_str(), t.prompt()->size());
    }
    if (t.history() != nullptr) {
        if (t.history()->size() > things::kMaxScriptHistoryEntries) { return std::nullopt; }
        body.history.reserve(t.history()->size());
        for (const auto* entry : *t.history()) {
            if (entry == nullptr || entry->size() > things::kMaxScriptPromptBytes) { return std::nullopt; }
            body.history.emplace_back(entry->c_str(), entry->size());
        }
    }
    return VWScriptRequestPacket{t.request(), std::move(body)};
}

void VWScriptRequestPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    const auto source = builder.CreateString(body_.source);
    const auto prompt = builder.CreateString(body_.prompt);
    std::vector<flatbuffers::Offset<flatbuffers::String>> history_offsets;
    history_offsets.reserve(body_.history.size());
    for (const auto& entry : body_.history) {
        history_offsets.push_back(builder.CreateString(entry));
    }
    const auto history = builder.CreateVector(history_offsets);
    const auto root = wire::CreateScriptRequest(
        builder, request_, static_cast<std::uint64_t>(body_.thing),
        static_cast<wire::ScriptAction>(body_.action), source, prompt, history);
    TablePayload<wire::ScriptRequest>::append(builder, root, out);
}

}  // namespace vw::packets
