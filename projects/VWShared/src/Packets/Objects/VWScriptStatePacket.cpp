#include <VWShared/Packets/Objects/VWScriptStatePacket.hpp>

#include <VWSchemas/objects/ScriptState_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>

namespace vw::packets {
namespace {

bool read_bounded(const flatbuffers::String* src, std::size_t limit, std::string& out) {
    if (src == nullptr) { return true; }
    if (src->size() > limit) { return false; }
    out.assign(src->c_str(), src->size());
    return true;
}

}  // namespace

std::optional<VWScriptStatePacket> VWScriptStatePacket::do_parse(ByteView payload) {
    const auto parsed = TablePayload<wire::ScriptState>::parse(payload);
    if (!parsed) { return std::nullopt; }
    const auto& t = parsed->table();
    const auto ai_status = static_cast<things::ScriptAiStatus>(t.ai_status());
    if (!things::is_valid(ai_status)) { return std::nullopt; }

    things::ScriptState state{};
    state.thing = ThingId{t.thing()};
    state.can_edit = t.can_edit();
    state.is_running = t.is_running();
    state.can_undo = t.can_undo();
    state.cpu_micros = t.cpu_micros();
    state.memory_bytes = t.memory_bytes();
    state.ai_status = ai_status;

    if (!read_bounded(t.source(), things::kMaxScriptBytes, state.source) ||
        !read_bounded(t.ai_reply(), things::kMaxScriptReplyBytes, state.ai_reply) ||
        !read_bounded(t.ai_proposed_source(), things::kMaxScriptBytes, state.ai_proposed_source) ||
        !read_bounded(t.notice(), things::kMaxScriptPromptBytes, state.notice)) {
        return std::nullopt;
    }

    if (t.diagnostics() != nullptr) {
        if (t.diagnostics()->size() > things::kMaxScriptDiagnostics) { return std::nullopt; }
        state.diagnostics.reserve(t.diagnostics()->size());
        for (const auto* entry : *t.diagnostics()) {
            if (entry == nullptr) { return std::nullopt; }
            things::ScriptDiagnosticWire d{};
            d.is_error = entry->is_error();
            d.line = entry->line();
            d.column = entry->column();
            if (!read_bounded(entry->code(), 32, d.code) ||
                !read_bounded(entry->message(), 512, d.message)) {
                return std::nullopt;
            }
            state.diagnostics.push_back(std::move(d));
        }
    }

    if (t.console() != nullptr) {
        if (t.console()->size() > things::kMaxScriptConsoleLines) { return std::nullopt; }
        state.console.reserve(t.console()->size());
        for (const auto* line : *t.console()) {
            if (line == nullptr || line->size() > 512) { return std::nullopt; }
            state.console.emplace_back(line->c_str(), line->size());
        }
    }

    return VWScriptStatePacket{t.request(), std::move(state)};
}

void VWScriptStatePacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    const auto source = builder.CreateString(state_.source);
    const auto ai_reply = builder.CreateString(state_.ai_reply);
    const auto ai_proposed = builder.CreateString(state_.ai_proposed_source);
    const auto notice = builder.CreateString(state_.notice);

    std::vector<flatbuffers::Offset<wire::ScriptDiagnosticEntry>> diag_offsets;
    diag_offsets.reserve(state_.diagnostics.size());
    for (const auto& d : state_.diagnostics) {
        diag_offsets.push_back(wire::CreateScriptDiagnosticEntry(
            builder, d.is_error, builder.CreateString(d.code), d.line, d.column,
            builder.CreateString(d.message)));
    }
    const auto diagnostics = builder.CreateVector(diag_offsets);

    std::vector<flatbuffers::Offset<flatbuffers::String>> console_offsets;
    console_offsets.reserve(state_.console.size());
    for (const auto& line : state_.console) { console_offsets.push_back(builder.CreateString(line)); }
    const auto console = builder.CreateVector(console_offsets);

    const auto root = wire::CreateScriptState(
        builder, request_, static_cast<std::uint64_t>(state_.thing), state_.can_edit,
        state_.is_running, state_.can_undo, source, diagnostics, console, state_.cpu_micros,
        state_.memory_bytes, static_cast<wire::ScriptAiStatus>(state_.ai_status), ai_reply,
        ai_proposed, notice);
    TablePayload<wire::ScriptState>::append(builder, root, out);
}

}  // namespace vw::packets
