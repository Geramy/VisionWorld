#include <VWScripting/Runtime/ScriptInstance.hpp>

#include <VWScripting/Runtime/ScriptBindings.hpp>

#include <lua.h>
#include <lualib.h>

#include <algorithm>
#include <utility>

namespace vw::scripting {

ScriptInstance::ScriptInstance(ThingId thing, PersonId owner, ScriptHost& host,
                               SendCallback on_send, const double& world_time, ScriptLimits limits)
    : thing_(thing), owner_(owner), host_(host), on_send_(std::move(on_send)),
      world_time_(world_time), sandbox_(limits) {
    if (sandbox_.state() != nullptr) ScriptBindings::install(*this);
}

ScriptInstance::~ScriptInstance() { release_refs(); }

void ScriptInstance::release_refs() {
    lua_State* L = sandbox_.state();
    if (L == nullptr) return;
    for (const auto& w : waiting_) lua_unref(L, w.ref);
    waiting_.clear();
    for (const auto& t : timers_) { if (!t.cancelled) lua_unref(L, t.fn_ref); }
    timers_.clear();
    for (const auto& h : part_clicks_) lua_unref(L, h.fn_ref);
    part_clicks_.clear();
    for (const int ref : menu_actions_) lua_unref(L, ref);
    menu_actions_.clear();
    for (const auto& h : part_controls_) lua_unref(L, h.fn_ref);
    part_controls_.clear();
}

std::optional<ScriptError> ScriptInstance::load(const BytecodeCache::Compiled& compiled) {
    lua_State* L = sandbox_.state();
    if (L == nullptr) return ScriptError{.line = 0, .message = "VM unavailable"};
    lua_State* init = lua_newthread(L);
    const int init_ref = lua_ref(L, -1);
    lua_pop(L, 1);
    luaL_sandboxthread(init);
    lua_pushvalue(init, LUA_GLOBALSINDEX);
    lua_xmove(init, L, 1);
    lua_setfield(L, LUA_REGISTRYINDEX, "vw.env");

    if (luau_load(init, "script", compiled.bytecode.data(), compiled.bytecode.size(), 0) != 0) {
        std::string msg = lua_tostring(init, -1) ? lua_tostring(init, -1) : "load error";
        lua_unref(L, init_ref);
        return ScriptError{.line = 0, .message = std::move(msg)};
    }
    sandbox_.compile_native(init, -1);
    sandbox_.reset_budget();
    const int status = lua_resume(init, nullptr, 0);
    if (status != LUA_OK && status != LUA_YIELD) {
        std::string msg = lua_tostring(init, -1) ? lua_tostring(init, -1) : "runtime error";
        lua_unref(L, init_ref);
        return ScriptError{.line = 0, .message = std::move(msg)};
    }
    if (status == LUA_YIELD) waiting_.push_back({.ref = init_ref, .thread = init, .wake_at = world_time_ + pending_wait_});
    else lua_unref(L, init_ref);
    loaded_ = true;
    return std::nullopt;
}

void ScriptInstance::resume_thread(lua_State* thread, int thread_ref, int nargs) {
    sandbox_.reset_budget();
    pending_wait_ = 0.0;
    const int status = lua_resume(thread, nullptr, nargs);
    if (status == LUA_YIELD) {
        waiting_.push_back({.ref = thread_ref, .thread = thread, .wake_at = world_time_ + pending_wait_});
        return;
    }
    if (status != LUA_OK) {
        const char* err = lua_tostring(thread, -1);
        record_error(err != nullptr ? err : "script runtime error");
    }
    lua_unref(sandbox_.state(), thread_ref);
}

void ScriptInstance::dispatch(std::string_view event_name,
                              const std::function<int(lua_State*)>& push_args) {
    if (!loaded_) return;
    lua_State* L = sandbox_.state();
    lua_getfield(L, LUA_REGISTRYINDEX, "vw.env");
    if (!lua_istable(L, -1)) { lua_pop(L, 1); return; }
    lua_getfield(L, -1, std::string{event_name}.c_str());
    if (!lua_isfunction(L, -1)) { lua_pop(L, 2); return; }
    if (waiting_.size() >= sandbox_.limits().max_threads) {
        lua_pop(L, 2);
        record_error("too many waiting threads");
        return;
    }
    lua_State* co = lua_newthread(L);
    const int ref = lua_ref(L, -1);
    lua_pop(L, 1);
    lua_pushvalue(L, -2);
    lua_xmove(L, co, 1);
    lua_replace(co, LUA_GLOBALSINDEX);
    lua_xmove(L, co, 1);
    lua_pop(L, 1);
    const int nargs = push_args ? push_args(co) : 0;
    resume_thread(co, ref, nargs);
}

void ScriptInstance::step(double dt) {
    if (!loaded_) return;
    std::vector<WaitingThread> due_threads;
    std::erase_if(waiting_, [&](const WaitingThread& w) {
        if (w.wake_at <= world_time_ + 1e-9) { due_threads.push_back(w); return true; }
        return false;
    });
    for (const auto& w : due_threads) resume_thread(w.thread, w.ref, 0);

    std::vector<TimerEntry> due_timers;
    std::erase_if(timers_, [&](const TimerEntry& t) {
        if (t.cancelled) return true;
        if (t.fire_at <= world_time_ + 1e-9) { due_timers.push_back(t); return true; }
        return false;
    });
    for (const auto& t : due_timers) {
        if (!spawn_thread(t.fn_ref)) record_error("too many running threads");
        lua_unref(sandbox_.state(), t.fn_ref);
    }
    dispatch("loop", [dt](lua_State* co) { lua_pushnumber(co, dt); return 1; });
}

void ScriptInstance::on_spawn() { dispatch("onSpawn", nullptr); }
void ScriptInstance::on_load(double slept) { dispatch("onLoad", [slept](lua_State* co) { lua_pushnumber(co, slept); return 1; }); }
void ScriptInstance::on_unload() { dispatch("onUnload", nullptr); }
void ScriptInstance::on_touch(PlayerId p) { dispatch("onTouch", [p](lua_State* c) { ScriptBindings::push_player(c, p); return 1; }); }
void ScriptInstance::on_click(PlayerId p, std::string_view part_name, std::uint32_t part_id) {
    if (!loaded_) return;
    const auto push = [p, part_name, part_id](lua_State* c) {
        ScriptBindings::push_player(c, p); lua_pushlstring(c, part_name.data(), part_name.size()); lua_pushinteger(c, static_cast<int>(part_id)); return 3;
    };
    for (const auto& h : part_clicks_) {
        if ((h.part_id != 0 && h.part_id == part_id) || (!h.part_name.empty() && h.part_name == part_name)) call_ref(h.fn_ref, push);
    }
    dispatch("onClick", push);
}
void ScriptInstance::on_player_near(PlayerId p) { dispatch("onPlayerNear", [p](lua_State* c) { ScriptBindings::push_player(c, p); return 1; }); }
void ScriptInstance::on_player_far(PlayerId p) { dispatch("onPlayerFar", [p](lua_State* c) { ScriptBindings::push_player(c, p); return 1; }); }
void ScriptInstance::on_sit(PlayerId p, std::string_view seat) {
    dispatch("onSit", [p, seat](lua_State* c) { ScriptBindings::push_player(c, p); lua_pushlstring(c, seat.data(), seat.size()); return 2; });
}
void ScriptInstance::on_stand(PlayerId p, std::string_view seat) {
    dispatch("onStand", [p, seat](lua_State* c) { ScriptBindings::push_player(c, p); lua_pushlstring(c, seat.data(), seat.size()); return 2; });
}
void ScriptInstance::on_menu_option(PlayerId p, std::string_view name) {
    if (!loaded_) return;
    const auto push = [p, name](lua_State* c) { ScriptBindings::push_player(c, p); lua_pushlstring(c, name.data(), name.size()); return 2; };
    for (const int ref : menu_actions_) call_ref(ref, push);
    dispatch("onMenuAction", push);
    dispatch("onMenuOption", push);
}
void ScriptInstance::on_control(PlayerId p, std::string_view part_name, std::uint32_t part_id,
                                double x, double y, bool active) {
    if (!loaded_) return;
    const auto push_part = [p, x, y, active](lua_State* c) {
        ScriptBindings::push_player(c, p); lua_pushnumber(c, x); lua_pushnumber(c, y); lua_pushboolean(c, active ? 1 : 0); return 4;
    };
    for (const auto& h : part_controls_) {
        if ((h.part_id != 0 && h.part_id == part_id) || (!h.part_name.empty() && h.part_name == part_name)) call_ref(h.fn_ref, push_part);
    }
    dispatch("onControl", [p, part_name, x, y, active](lua_State* c) {
        ScriptBindings::push_player(c, p); lua_pushlstring(c, part_name.data(), part_name.size());
        lua_pushnumber(c, x); lua_pushnumber(c, y); lua_pushboolean(c, active ? 1 : 0); return 5;
    });
}
void ScriptInstance::on_message(std::string_view name, const ScriptValue& value) {
    dispatch("onMessage", [name, &value](lua_State* c) { lua_pushlstring(c, name.data(), name.size()); ScriptBindings::push_value(c, value); return 2; });
}
void ScriptInstance::on_attach(PlayerId p, std::string_view point, bool is_hud) {
    set_attachment(WearAttachment{.player = p, .point = std::string{point}, .is_hud = is_hud});
    dispatch("onAttach", [p, point](lua_State* c) { ScriptBindings::push_player(c, p); lua_pushlstring(c, point.data(), point.size()); return 2; });
}
void ScriptInstance::on_detach(PlayerId p) {
    set_attachment(std::nullopt); dispatch("onDetach", [p](lua_State* c) { ScriptBindings::push_player(c, p); return 1; });
}
void ScriptInstance::on_collide(ThingId other, double speed) {
    dispatch("onCollide", [other, speed](lua_State* c) { lua_pushnumber(c, static_cast<double>(static_cast<std::uint64_t>(other))); lua_pushnumber(c, speed); return 2; });
}
void ScriptInstance::on_joint_changed(double a, double b) {
    dispatch("onJointChanged", [a, b](lua_State* c) { lua_pushnumber(c, a); lua_pushnumber(c, b); return 2; });
}

bool ScriptInstance::can_use(PlayerId p) {
    if (!loaded_) return true;
    lua_State* L = sandbox_.state();
    lua_getfield(L, LUA_REGISTRYINDEX, "vw.env");
    if (!lua_istable(L, -1)) { lua_pop(L, 1); return true; }
    lua_getfield(L, -1, "canUse");
    if (!lua_isfunction(L, -1)) { lua_pop(L, 2); return true; }
    ScriptBindings::push_player(L, p);
    sandbox_.reset_budget();
    if (lua_pcall(L, 1, 1, 0) != LUA_OK) {
        const char* err = lua_tostring(L, -1);
        record_error(err != nullptr ? err : "canUse error");
        lua_pop(L, 2); return true;
    }
    const bool allowed = lua_toboolean(L, -1) != 0;
    lua_pop(L, 2);
    return allowed;
}
void ScriptInstance::emit_send(std::string name, ScriptValue value) {
    if (on_send_) on_send_({.sender = thing_, .owner = owner_, .name = std::move(name), .value = std::move(value)});
}
void ScriptInstance::log_print(std::string text) {
    if (console_.size() >= sandbox_.limits().max_console_lines) console_.erase(console_.begin());
    console_.push_back(std::move(text));
}
void ScriptInstance::record_error(std::string message) { errors_.push_back({.line = 0, .message = std::move(message)}); }
std::uint64_t ScriptInstance::schedule_timer(double seconds, int fn_ref) {
    if (timers_.size() >= sandbox_.limits().max_timers) { lua_unref(sandbox_.state(), fn_ref); return 0; }
    const auto id = next_timer_id_++;
    timers_.push_back({.id = id, .fn_ref = fn_ref, .fire_at = world_time_ + std::max(0.0, seconds)});
    return id;
}
void ScriptInstance::cancel_timer(std::uint64_t id) {
    for (auto& t : timers_) if (t.id == id && !t.cancelled) { t.cancelled = true; lua_unref(sandbox_.state(), t.fn_ref); }
}
bool ScriptInstance::spawn_thread(int fn_ref) {
    if (waiting_.size() >= sandbox_.limits().max_threads) return false;
    call_ref(fn_ref, nullptr); return true;
}
void ScriptInstance::call_ref(int fn_ref, const std::function<int(lua_State*)>& push_args) {
    if (waiting_.size() >= sandbox_.limits().max_threads) { record_error("too many waiting threads"); return; }
    lua_State* L = sandbox_.state();
    lua_State* co = lua_newthread(L);
    const int ref = lua_ref(L, -1);
    lua_pop(L, 1);
    lua_getfield(L, LUA_REGISTRYINDEX, "vw.env"); lua_xmove(L, co, 1); lua_replace(co, LUA_GLOBALSINDEX);
    lua_getref(L, fn_ref); lua_xmove(L, co, 1);
    resume_thread(co, ref, push_args ? push_args(co) : 0);
}
void ScriptInstance::register_part_click(std::string part_name, std::uint32_t part_id, int fn_ref) {
    if (part_clicks_.size() >= 64) { lua_unref(sandbox_.state(), fn_ref); return; }
    part_clicks_.push_back({std::move(part_name), part_id, fn_ref});
}
void ScriptInstance::register_menu_action(int fn_ref) {
    if (menu_actions_.size() >= 16) { lua_unref(sandbox_.state(), fn_ref); return; } else menu_actions_.push_back(fn_ref);
}
void ScriptInstance::register_part_control(std::string part_name, std::uint32_t part_id, int fn_ref) {
    if (part_controls_.size() >= 64) { lua_unref(sandbox_.state(), fn_ref); return; }
    part_controls_.push_back({std::move(part_name), part_id, fn_ref});
}

}  // namespace vw::scripting
