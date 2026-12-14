#include <VWScripting/Runtime/ScriptBindings.hpp>

#include <VWScripting/Runtime/ObjectBindings.hpp>
#include <VWScripting/Runtime/PlayerBindings.hpp>
#include <VWScripting/Runtime/ScriptInstance.hpp>

#include <lua.h>
#include <lualib.h>

#include <cmath>
#include <cstdint>
#include <string>

namespace vw::scripting {
namespace {

constexpr const char* kInstanceRegistryKey = "vw.instance";

struct TimerHandle {
    std::uint64_t id = 0;
};

int l_wait(lua_State* L) {
    auto* self = ScriptBindings::owner_of(L);
    const double seconds = luaL_optnumber(L, 1, 0.0);
    if (!lua_isyieldable(L)) {
        luaL_error(L, "wait() cannot be called here");
    }
    self->request_wait(std::isfinite(seconds) ? seconds : 0.0);
    return lua_yield(L, 0);
}

int l_after(lua_State* L) {
    auto* self = ScriptBindings::owner_of(L);
    const double seconds = luaL_checknumber(L, 1);
    luaL_checktype(L, 2, LUA_TFUNCTION);
    const int fn_ref = lua_ref(L, 2);
    const auto id = self->schedule_timer(std::isfinite(seconds) ? seconds : 0.0, fn_ref);
    auto* handle = static_cast<TimerHandle*>(lua_newuserdata(L, sizeof(TimerHandle)));
    handle->id = id;
    luaL_getmetatable(L, ScriptBindings::kTimerMeta);
    lua_setmetatable(L, -2);
    return 1;
}

int l_start(lua_State* L) {
    auto* self = ScriptBindings::owner_of(L);
    luaL_checktype(L, 1, LUA_TFUNCTION);
    const int fn_ref = lua_ref(L, 1);
    if (!self->spawn_thread(fn_ref)) {
        lua_unref(L, fn_ref);
        luaL_error(L, "too many running threads");
    }
    return 0;
}

int l_time(lua_State* L) {
    lua_pushnumber(L, ScriptBindings::owner_of(L)->now());
    return 1;
}

int l_send(lua_State* L) {
    auto* self = ScriptBindings::owner_of(L);
    const std::string name = luaL_checkstring(L, 1);
    const auto val = ScriptBindings::read_value(L, 2);
    if (!val) {
        luaL_error(L, "send() value must be boolean, number, or string");
    }
    self->emit_send(name, *val);
    return 0;
}

int l_print(lua_State* L) {
    auto* self = ScriptBindings::owner_of(L);
    std::string line;
    const int nargs = lua_gettop(L);
    for (int i = 1; i <= nargs; ++i) {
        if (i > 1) {
            line += '\t';
        }
        std::size_t len = 0;
        const char* str = luaL_tolstring(L, i, &len);
        line.append(str != nullptr ? str : "", len);
        lua_pop(L, 1);
    }
    self->log_print(std::move(line));
    return 0;
}

int l_timer_cancel(lua_State* L) {
    auto* handle = static_cast<TimerHandle*>(luaL_checkudata(L, 1, ScriptBindings::kTimerMeta));
    ScriptBindings::owner_of(L)->cancel_timer(handle->id);
    return 0;
}

}  // namespace

void ScriptBindings::install(ScriptInstance& instance) {
    lua_State* L = instance.state();
    lua_pushlightuserdata(L, &instance);
    lua_setfield(L, LUA_REGISTRYINDEX, kInstanceRegistryKey);

    PlayerBindings::register_metatable(L);
    ObjectBindings::register_metatable(L);

    luaL_newmetatable(L, kTimerMeta);
    lua_newtable(L);
    lua_pushcfunction(L, l_timer_cancel, "cancel");
    lua_setfield(L, -2, "cancel");
    lua_setfield(L, -2, "__index");
    lua_setreadonly(L, -1, 1);
    lua_pop(L, 1);

    lua_setreadonly(L, LUA_GLOBALSINDEX, 0);
    lua_pushcfunction(L, l_wait, "wait");
    lua_setglobal(L, "wait");
    lua_pushcfunction(L, l_after, "after");
    lua_setglobal(L, "after");
    lua_pushcfunction(L, l_start, "start");
    lua_setglobal(L, "start");
    lua_pushcfunction(L, l_time, "time");
    lua_setglobal(L, "time");
    lua_pushcfunction(L, l_send, "send");
    lua_setglobal(L, "send");
    lua_pushcfunction(L, l_print, "print");
    lua_setglobal(L, "print");
    ObjectBindings::push_global(L);
    lua_setreadonly(L, LUA_GLOBALSINDEX, 1);
}

void ScriptBindings::push_player(lua_State* L, PlayerId player) { PlayerBindings::push(L, player); }

void ScriptBindings::push_value(lua_State* L, const ScriptValue& value) {
    if (const auto* b = std::get_if<bool>(&value)) {
        lua_pushboolean(L, *b);
    } else if (const auto* d = std::get_if<double>(&value)) {
        lua_pushnumber(L, *d);
    } else if (const auto* s = std::get_if<std::string>(&value)) {
        lua_pushlstring(L, s->data(), s->size());
    }
}

std::optional<ScriptValue> ScriptBindings::read_value(lua_State* L, int index) {
    switch (lua_type(L, index)) {
        case LUA_TBOOLEAN: return ScriptValue{lua_toboolean(L, index) != 0};
        case LUA_TNUMBER: return ScriptValue{lua_tonumber(L, index)};
        case LUA_TSTRING: {
            std::size_t len = 0;
            const char* str = lua_tolstring(L, index, &len);
            return ScriptValue{std::string{str, len}};
        }
        default: return std::nullopt;
    }
}

ScriptInstance* ScriptBindings::owner_of(lua_State* L) {
    lua_getfield(L, LUA_REGISTRYINDEX, kInstanceRegistryKey);
    auto* ptr = static_cast<ScriptInstance*>(lua_touserdata(L, -1));
    lua_pop(L, 1);
    return ptr;
}

}  // namespace vw::scripting
