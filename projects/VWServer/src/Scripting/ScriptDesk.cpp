#include <VWServer/Scripting/ScriptDesk.hpp>

#include <algorithm>
#include <sstream>

namespace vw::server {
namespace {

std::string format_console(const scripting::ScriptInstance* inst) {
    if (inst == nullptr) { return {}; }
    std::ostringstream out;
    for (const auto& line : inst->console()) { out << line << '\n'; }
    for (const auto& err : inst->errors()) {
        out << "[error line " << err.line << "] " << err.message << '\n';
    }
    return out.str();
}

}  // namespace

ScriptDesk::ScriptDesk(scripting::ScriptEngine& engine, ScriptAiConfig ai_config, ScriptAiPostFn ai_post)
    : engine_(engine), worker_(std::move(ai_config), std::move(ai_post)) {}

scripting::ScriptWorkspace& ScriptDesk::workspace_for(ThingId thing) {
    return workspaces_[thing];
}

std::vector<things::ScriptDiagnosticWire> ScriptDesk::to_wire(
    const std::vector<scripting::ScriptDiagnostic>& diags) {
    std::vector<things::ScriptDiagnosticWire> out;
    const std::size_t n = std::min(diags.size(), things::kMaxScriptDiagnostics);
    out.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        const auto& d = diags[i];
        out.push_back({d.severity == scripting::ScriptDiagnostic::Severity::Error, d.code, d.line,
                       d.column, d.message});
    }
    return out;
}

things::ScriptState ScriptDesk::build_state(ThingId thing, bool can_edit,
                                            const std::vector<scripting::ScriptDiagnostic>& diags,
                                            things::ScriptAiStatus ai_status, std::string ai_reply,
                                            std::string ai_proposed, std::string notice) {
    things::ScriptState s{};
    s.thing = thing;
    s.can_edit = can_edit;
    const auto* inst = engine_.find(thing);
    s.is_running = inst != nullptr && inst->is_loaded();
    if (can_edit) {
        const auto& ws = workspace_for(thing);
        s.source = ws.main_source();
        s.can_undo = ws.can_undo();
        s.diagnostics = to_wire(diags);
        if (inst != nullptr) {
            s.memory_bytes = static_cast<std::uint32_t>(
                std::min<std::size_t>(inst->memory_used(), 0xFFFF'FFFFU));
            for (const auto& line : inst->console()) {
                if (s.console.size() >= things::kMaxScriptConsoleLines) { break; }
                s.console.push_back(line.substr(0, 500));
            }
            for (const auto& err : inst->errors()) {
                if (s.console.size() >= things::kMaxScriptConsoleLines) { break; }
                s.console.push_back(
                    ("[error line " + std::to_string(err.line) + "] " + err.message).substr(0, 500));
            }
        }
    }
    s.ai_status = ai_status;
    s.ai_reply = std::move(ai_reply);
    s.ai_proposed_source = std::move(ai_proposed);
    s.notice = std::move(notice);
    return s;
}

ScriptDesk::Outgoing ScriptDesk::handle(PeerId peer, PersonId person, std::uint32_t request_id,
                                        const things::ScriptRequest& req,
                                        const AccessCheckFn& access) {
    const auto perm = access(person, req.thing);
    if (!perm.can_edit) {
        return {peer, request_id,
                build_state(req.thing, false, {}, things::ScriptAiStatus::Idle, {}, {},
                            "You do not have permission to edit scripts on this object.")};
    }

    auto& ws = workspace_for(req.thing);
    ws.set_object_json(perm.object_json.empty() ? "{}" : perm.object_json);
    ws.set_console_log(format_console(engine_.find(req.thing)));

    switch (req.action) {
        case things::ScriptAction::Load: {
            const auto diags = ws.check("/scripts/main.luau");
            return {peer, request_id,
                    build_state(req.thing, true, diags, things::ScriptAiStatus::Idle, {}, {}, {})};
        }
        case things::ScriptAction::Check: {
            const auto diags = scripting::ScriptChecker::check(req.source);
            return {peer, request_id,
                    build_state(req.thing, true, diags, things::ScriptAiStatus::Idle, {}, {},
                                scripting::ScriptChecker::has_errors(diags) ? "Found script errors."
                                                                            : "Script check passed.")};
        }
        case things::ScriptAction::SaveAndRun: {
            const auto diags = scripting::ScriptChecker::check(req.source);
            if (scripting::ScriptChecker::has_errors(diags)) {
                return {peer, request_id,
                        build_state(req.thing, true, diags, things::ScriptAiStatus::Idle, {}, {},
                                    "Fix compiler errors before running.")};
            }
            const auto wrote = ws.write_file("/scripts/main.luau", req.source);
            if (!wrote.ok) {
                return {peer, request_id,
                        build_state(req.thing, true, diags, things::ScriptAiStatus::Idle, {}, {},
                                    wrote.message)};
            }
            if (const auto err = engine_.load(req.thing, person, req.source, false)) {
                return {peer, request_id,
                        build_state(req.thing, true,
                                    {{scripting::ScriptDiagnostic::Severity::Error, "E003", err->line, 1,
                                      err->message}},
                                    things::ScriptAiStatus::Idle, {}, {}, "Script failed to start.")};
            }
            if (persist_) { persist_(req.thing, req.source, true); }
            return {peer, request_id,
                    build_state(req.thing, true, diags, things::ScriptAiStatus::Idle, {}, {},
                                "Saved and running.")};
        }
        case things::ScriptAction::Stop: {
            engine_.unload(req.thing);
            if (persist_) { persist_(req.thing, ws.main_source(), false); }
            return {peer, request_id,
                    build_state(req.thing, true, {}, things::ScriptAiStatus::Idle, {}, {},
                                "Script stopped.")};
        }
        case things::ScriptAction::Undo: {
            const auto res = ws.undo();
            const auto diags = ws.check("/scripts/main.luau");
            return {peer, request_id,
                    build_state(req.thing, true, diags, things::ScriptAiStatus::Idle, {}, {},
                                res.message)};
        }
        case things::ScriptAction::AskAi: {
            auto snapshot = ws;
            if (!req.source.empty()) { static_cast<void>(snapshot.write_file("/scripts/main.luau", req.source)); }
            const auto status = worker_.enqueue({peer, person, request_id, req.thing,
                                                 {req.prompt, req.history, std::move(snapshot)}});
            if (status != ScriptAiWorker::EnqueueStatus::Accepted) {
                const std::string msg =
                    status == ScriptAiWorker::EnqueueStatus::RateLimited
                        ? "Hourly AI helper allowance reached. Try again later."
                        : (status == ScriptAiWorker::EnqueueStatus::AlreadyBusy
                               ? "AI helper is already working on your previous request."
                               : "AI helper is busy right now. Try again shortly.");
                return {peer, request_id,
                        build_state(req.thing, true, {}, things::ScriptAiStatus::Error, msg, {}, msg)};
            }
            return {peer, request_id,
                    build_state(req.thing, true, {}, things::ScriptAiStatus::Working,
                                "Thinking about your script...", {}, {})};
        }
    }
    return {peer, request_id, build_state(req.thing, false, {}, things::ScriptAiStatus::Idle, {}, {}, {})};
}

std::vector<ScriptDesk::Outgoing> ScriptDesk::poll_ai() {
    std::vector<Outgoing> out;
    for (auto& done : worker_.drain_completed()) {
        const auto status = done.reply.ok ? things::ScriptAiStatus::Ready : things::ScriptAiStatus::Error;
        out.push_back({done.peer, done.request_id,
                       build_state(done.thing, true, done.reply.diagnostics, status,
                                   std::move(done.reply.text), std::move(done.reply.proposed_source),
                                   {})});
    }
    return out;
}

void ScriptDesk::restore_saved(ThingId thing, PersonId owner, const std::string& source,
                               bool is_enabled) {
    static_cast<void>(workspace_for(thing).write_file("/scripts/main.luau", source));
    if (is_enabled && !source.empty()) {
        static_cast<void>(engine_.load(thing, owner, source, false));
    }
}

}  // namespace vw::server
