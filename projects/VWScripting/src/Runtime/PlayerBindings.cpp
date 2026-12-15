#include <VWScripting/Runtime/PlayerBindings.hpp>

#include <VWScripting/Runtime/ScriptBindings.hpp>
#include <VWScripting/Runtime/ScriptInstance.hpp>

#include <lua.h>
#include <lualib.h>

#include <cmath>
#include <string>

namespace vw::scripting {
namespace {

struct PlayerHandle {
    PlayerId id{};
};

PlayerId check_player(lua_State* L) {
    return PlayerBindings::check(L, 1);
}

bool is_finite_vec(const ScriptVec3& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

int l_id(lua_State* L) {
    auto* self = ScriptBindings::owner_of(L);
    const auto info = self->host().find_player ? self->host().find_player(check_player(L)) : std::nullopt;
    if (!info) {
        lua_pushstring(L, "");
        return 1;
    }
    lua_pushlstring(L, info->stable_id.data(), info->stable_id.size());
    return 1;
}

int l_name(lua_State* L) {
    auto* self = ScriptBindings::owner_of(L);
    const auto info = self->host().find_player ? self->host().find_player(check_player(L)) : std::nullopt;
    if (!info) {
        lua_pushstring(L, "");
        return 1;
    }
    lua_pushlstring(L, info->name.data(), info->name.size());
    return 1;
}

int l_is_owner(lua_State* L) {
    auto* self = ScriptBindings::owner_of(L);
    const auto info = self->host().find_player ? self->host().find_player(check_player(L)) : std::nullopt;
    lua_pushboolean(L, info && info->person != PersonId{} && info->person == self->owner());
    return 1;
}

int l_is_friend(lua_State* L) {
    auto* self = ScriptBindings::owner_of(L);
    const auto info = self->host().find_player ? self->host().find_player(check_player(L)) : std::nullopt;
    const bool friend_ok =
        info && self->host().is_friend && self->host().is_friend(self->owner(), info->person);
    lua_pushboolean(L, friend_ok);
    return 1;
}

int l_is_wearing(lua_State* L) {
    auto* self = ScriptBindings::owner_of(L);
    lua_pushboolean(L, self->is_worn_by(check_player(L)));
    return 1;
}

int l_position(lua_State* L) {
    auto* self = ScriptBindings::owner_of(L);
    const auto info = self->host().find_player ? self->host().find_player(check_player(L)) : std::nullopt;
    const auto pos = info ? info->position : ScriptVec3{};
    lua_pushnumber(L, pos.x);
    lua_pushnumber(L, pos.y);
    lua_pushnumber(L, pos.z);
    return 3;
}

int l_apply_impulse(lua_State* L) {
    auto* self = ScriptBindings::owner_of(L);
    const auto target = check_player(L);
    const ScriptVec3 imp{luaL_checknumber(L, 2), luaL_checknumber(L, 3), luaL_checknumber(L, 4)};
    if (!self->is_worn_by(target) || !is_finite_vec(imp) || !self->host().player_apply_impulse) {
        lua_pushboolean(L, 0);
        return 1;
    }
    lua_pushboolean(L, self->host().player_apply_impulse(target, imp));
    return 1;
}

int l_set_velocity(lua_State* L) {
    auto* self = ScriptBindings::owner_of(L);
    const auto target = check_player(L);
    const ScriptVec3 vel{luaL_checknumber(L, 2), luaL_checknumber(L, 3), luaL_checknumber(L, 4)};
    if (!self->is_worn_by(target) || !is_finite_vec(vel) || !self->host().player_set_velocity) {
        lua_pushboolean(L, 0);
        return 1;
    }
    lua_pushboolean(L, self->host().player_set_velocity(target, vel));
    return 1;
}

int l_move_to(lua_State* L) {
    auto* self = ScriptBindings::owner_of(L);
    const auto target = check_player(L);
    const ScriptVec3 pos{luaL_checknumber(L, 2), luaL_checknumber(L, 3), luaL_checknumber(L, 4)};
    if (!self->is_worn_by(target) || !is_finite_vec(pos) || !self->host().player_move_to) {
        lua_pushboolean(L, 0);
        return 1;
    }
    lua_pushboolean(L, self->host().player_move_to(target, pos));
    return 1;
}

int l_set_gravity_scale(lua_State* L) {
    auto* self = ScriptBindings::owner_of(L);
    const auto target = check_player(L);
    const double scale = luaL_checknumber(L, 2);
    if (!self->is_worn_by(target) || !std::isfinite(scale) || scale < 0.0 || scale > 4.0 ||
        !self->host().player_set_gravity_scale) {
        lua_pushboolean(L, 0);
        return 1;
    }
    lua_pushboolean(L, self->host().player_set_gravity_scale(target, scale));
    return 1;
}

int l_show_hud(lua_State* L) {
    auto* self = ScriptBindings::owner_of(L);
    const auto target = check_player(L);
    const std::string point = luaL_checkstring(L, 2);
    const std::string name = luaL_checkstring(L, 3);
    const std::string text = luaL_checkstring(L, 4);
    if (!self->is_worn_by(target) || !self->host().show_hud) {
        lua_pushboolean(L, 0);
        return 1;
    }
    lua_pushboolean(L, self->host().show_hud(target, point, name, text));
    return 1;
}

int l_hide_hud(lua_State* L) {
    auto* self = ScriptBindings::owner_of(L);
    const auto target = check_player(L);
    const std::string name = luaL_checkstring(L, 2);
    if (self->is_worn_by(target) && self->host().hide_hud) {
        self->host().hide_hud(target, name);
    }
    return 0;
}

constexpr luaL_Reg kMethods[] = {
    {"id", l_id},
    {"name", l_name},
    {"isOwner", l_is_owner},
    {"isFriend", l_is_friend},
    {"isWearing", l_is_wearing},
    {"position", l_position},
    {"applyImpulse", l_apply_impulse},
    {"setVelocity", l_set_velocity},
    {"moveTo", l_move_to},
    {"setGravityScale", l_set_gravity_scale},
    {"showHud", l_show_hud},
    {"hideHud", l_hide_hud},
    {nullptr, nullptr},
};

}  // namespace

void PlayerBindings::register_metatable(lua_State* L) {
    luaL_newmetatable(L, kMeta);
    lua_newtable(L);
    luaL_register(L, nullptr, kMethods);
    lua_setfield(L, -2, "__index");
    lua_setreadonly(L, -1, 1);
    lua_pop(L, 1);
}

void PlayerBindings::push(lua_State* L, PlayerId player) {
    auto* handle = static_cast<PlayerHandle*>(lua_newuserdata(L, sizeof(PlayerHandle)));
    handle->id = player;
    luaL_getmetatable(L, kMeta);
    lua_setmetatable(L, -2);
}

PlayerId PlayerBindings::check(lua_State* L, int index) {
    auto* handle = static_cast<PlayerHandle*>(luaL_checkudata(L, index, kMeta));
    return handle->id;
}

}  // namespace vw::scripting
