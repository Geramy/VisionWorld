#include <VWScripting/Runtime/PartBindings.hpp>

#include <VWScripting/Runtime/ScriptBindings.hpp>
#include <VWScripting/Runtime/ScriptInstance.hpp>

#include <lua.h>
#include <lualib.h>

#include <cmath>
#include <cstdint>
#include <string>

namespace vw::scripting {
namespace {

struct PartSelector {
    std::uint32_t id = 0;
    std::string name;
};

PartSelector read_part_selector(lua_State* L, int idx) {
    if (lua_type(L, idx) == LUA_TNUMBER) {
        const double raw = lua_tonumber(L, idx);
        if (!std::isfinite(raw) || raw < 0.0 || raw > 255.0) {
            luaL_error(L, "part id must be between 0 and 255");
        }
        return {.id = static_cast<std::uint32_t>(raw), .name = {}};
    }
    return {.id = 0, .name = luaL_checkstring(L, idx)};
}

int l_on_part_click(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const auto sel = read_part_selector(L, 2);
    luaL_checktype(L, 3, LUA_TFUNCTION);
    lua_pushvalue(L, 3);
    const int ref = lua_ref(L, -1);
    lua_pop(L, 1);
    s->register_part_click(sel.name, sel.id, ref);
    return 0;
}

int l_play_animation(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const std::string name = luaL_checkstring(L, 2);
    const bool loop = lua_gettop(L) >= 3 && lua_toboolean(L, 3) != 0;
    const double speed = luaL_optnumber(L, 4, 1.0);
    const bool ok = std::isfinite(speed) && s->host().play_animation &&
                    s->host().play_animation(s->thing(), name, loop, speed);
    lua_pushboolean(L, ok);
    return 1;
}

int l_stop_animation(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const std::string name = lua_gettop(L) >= 2 && !lua_isnil(L, 2) ? luaL_checkstring(L, 2) : "";
    if (s->host().stop_animation) {
        s->host().stop_animation(s->thing(), name);
    }
    return 0;
}

int l_set_part_transform(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const auto sel = read_part_selector(L, 2);
    const ScriptVec3 pos{luaL_optnumber(L, 3, 0.0), luaL_optnumber(L, 4, 0.0),
                         luaL_optnumber(L, 5, 0.0)};
    const ScriptVec3 rot{luaL_optnumber(L, 6, 0.0), luaL_optnumber(L, 7, 0.0),
                         luaL_optnumber(L, 8, 0.0)};
    const bool finite = std::isfinite(pos.x + pos.y + pos.z + rot.x + rot.y + rot.z);
    const bool ok = finite && s->host().set_part_transform &&
                    s->host().set_part_transform(s->thing(), sel.id, sel.name, pos, rot);
    lua_pushboolean(L, ok);
    return 1;
}

int l_set_part_solid(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const auto sel = read_part_selector(L, 2);
    const bool solid = lua_toboolean(L, 3) != 0;
    const bool ok = s->host().set_part_solid &&
                    s->host().set_part_solid(s->thing(), sel.id, sel.name, solid);
    lua_pushboolean(L, ok);
    return 1;
}

int l_get_parts(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    lua_newtable(L);
    if (s->host().get_parts) {
        const auto parts = s->host().get_parts(s->thing());
        for (std::size_t i = 0; i < parts.size(); ++i) {
            lua_newtable(L);
            lua_pushinteger(L, static_cast<int>(parts[i].id));
            lua_setfield(L, -2, "id");
            lua_pushlstring(L, parts[i].name.data(), parts[i].name.size());
            lua_setfield(L, -2, "name");
            lua_rawseti(L, -2, static_cast<int>(i + 1));
        }
    }
    return 1;
}

int l_get_animations(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    lua_newtable(L);
    if (s->host().get_animations) {
        const auto anims = s->host().get_animations(s->thing());
        for (std::size_t i = 0; i < anims.size(); ++i) {
            lua_newtable(L);
            lua_pushlstring(L, anims[i].name.data(), anims[i].name.size());
            lua_setfield(L, -2, "name");
            lua_pushnumber(L, anims[i].duration);
            lua_setfield(L, -2, "duration");
            lua_rawseti(L, -2, static_cast<int>(i + 1));
        }
    }
    return 1;
}

constexpr luaL_Reg kPartMethods[] = {
    {"onPartClick", l_on_part_click},
    {"playAnimation", l_play_animation},
    {"stopAnimation", l_stop_animation},
    {"setPartTransform", l_set_part_transform},
    {"setPartSolid", l_set_part_solid},
    {"getParts", l_get_parts},
    {"getAnimations", l_get_animations},
    {nullptr, nullptr},
};

}  // namespace

void PartBindings::register_methods(lua_State* L) { luaL_register(L, nullptr, kPartMethods); }

}  // namespace vw::scripting
