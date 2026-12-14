#pragma once

#include <VWScripting/Check/ScriptChecker.hpp>
#include <VWScripting/Runtime/ScriptEngine.hpp>
#include <VWScripting/Workspace/ScriptWorkspace.hpp>
#include <VWServer/Scripting/ScriptAiWorker.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Things/ThingScript.hpp>

#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

namespace vw::server {

/// Coordinates in-world script editing, checking, live hot-reload, console inspection, and
/// server-side AI helper requests on behalf of players who own or have build rights on an object.
class ScriptDesk {
public:
    struct Outgoing {
        PeerId peer{};
        std::uint32_t request_id = 0;
        things::ScriptState state;
    };

    struct ObjectAccess {
        bool can_edit = false;
        std::string object_json;
    };

    using AccessCheckFn = std::function<ObjectAccess(PersonId, ThingId)>;
    using PersistFn = std::function<void(ThingId, const std::string&, bool)>;

    explicit ScriptDesk(scripting::ScriptEngine& engine,
                        ScriptAiConfig ai_config = ScriptAiConfig::from_environment(),
                        ScriptAiPostFn ai_post = ScriptAiTransport::post_json);

    void set_persist_callback(PersistFn fn) { persist_ = std::move(fn); }

    /// Processes one client `ScriptRequest` and returns an immediate `ScriptState` reply.
    [[nodiscard]] Outgoing handle(PeerId peer, PersonId person, std::uint32_t request_id,
                                  const things::ScriptRequest& req, const AccessCheckFn& access);

    /// Drains finished background AI helper responses into ready `ScriptState` packets.
    [[nodiscard]] std::vector<Outgoing> poll_ai();

    void forget_thing(ThingId thing) { workspaces_.erase(thing); }
    void forget_peer(PeerId peer) { worker_.cancel_peer(peer); }

    /// Restores a previously persisted script from storage on startup.
    void restore_saved(ThingId thing, PersonId owner, const std::string& source, bool is_enabled);

private:
    static std::vector<things::ScriptDiagnosticWire> to_wire(
        const std::vector<scripting::ScriptDiagnostic>& diags);
    things::ScriptState build_state(ThingId thing, bool can_edit,
                                    const std::vector<scripting::ScriptDiagnostic>& diags,
                                    things::ScriptAiStatus ai_status, std::string ai_reply,
                                    std::string ai_proposed, std::string notice);
    scripting::ScriptWorkspace& workspace_for(ThingId thing);

    scripting::ScriptEngine& engine_;
    ScriptAiWorker worker_;
    PersistFn persist_;
    std::unordered_map<ThingId, scripting::ScriptWorkspace> workspaces_;
};

}  // namespace vw::server
