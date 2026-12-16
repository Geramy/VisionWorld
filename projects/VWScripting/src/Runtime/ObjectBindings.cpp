#include <VWScripting/Runtime/ControlBindings.hpp>
#include <VWScripting/Runtime/InteractBindings.hpp>
#include <VWScripting/Runtime/ObjectBindings.hpp>
#include <VWScripting/Runtime/PartBindings.hpp>

#include <VWScripting/Runtime/PlayerBindings.hpp>
#include <VWScripting/Runtime/ScriptBindings.hpp>
#include <VWScripting/Runtime/ScriptInstance.hpp>

#include <lua.h>
#include <lualib.h>

#include <cmath>
#include <string>

namespace vw::scripting {
namespace {

bool is_finite_vec(const ScriptVec3& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

PlayerId read_player_arg(lua_State* L, int idx) {
    struct PlayerHandle { PlayerId id{}; };
    return static_cast<PlayerHandle*>(luaL_checkudata(L, idx, PlayerBindings::kMeta))->id;
}

int l_move_to(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const ScriptVec3 p{luaL_checknumber(L, 2), luaL_checknumber(L, 3), luaL_checknumber(L, 4)};
    const double sec = luaL_checknumber(L, 5);
    if (s->host().move_to && is_finite_vec(p) && std::isfinite(sec)) s->host().move_to(s->thing(), p, sec);
    return 0;
}
int l_turn_to(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const double deg = luaL_checknumber(L, 2);
    const double sec = luaL_checknumber(L, 3);
    if (s->host().turn_to && std::isfinite(deg) && std::isfinite(sec) && sec >= 0.0)
        s->host().turn_to(s->thing(), deg, sec);
    return 0;
}
int l_spin(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const double dps = luaL_checknumber(L, 2);
    if (s->host().spin && std::isfinite(dps)) s->host().spin(s->thing(), dps);
    return 0;
}
int l_open(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    if (s->host().set_open) s->host().set_open(s->thing(), true);
    return 0;
}
int l_close(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    if (s->host().set_open) s->host().set_open(s->thing(), false);
    return 0;
}
int l_set_color(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const double r = luaL_checknumber(L, 2);
    const double g = luaL_checknumber(L, 3);
    const double b = luaL_checknumber(L, 4);
    if (s->host().set_color && std::isfinite(r) && std::isfinite(g) && std::isfinite(b))
        s->host().set_color(s->thing(), r, g, b);
    return 0;
}
int l_light(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    if (s->host().set_light) s->host().set_light(s->thing(), lua_toboolean(L, 2) != 0);
    return 0;
}
int l_set_text(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    if (s->host().set_text) s->host().set_text(s->thing(), luaL_checkstring(L, 2));
    return 0;
}
int l_play_sound(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    if (s->host().play_sound) s->host().play_sound(s->thing(), luaL_checkstring(L, 2));
    return 0;
}
int l_add_option(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    if (s->host().add_option) s->host().add_option(s->thing(), luaL_checkstring(L, 2));
    return 0;
}
int l_set_near(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const double metres = luaL_checknumber(L, 2);
    if (s->host().set_near && std::isfinite(metres) && metres >= 0.0)
        s->host().set_near(s->thing(), metres);
    return 0;
}
int l_give(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const bool ok = s->host().give && s->host().give(s->thing(), read_player_arg(L, 2), luaL_checkstring(L, 3));
    lua_pushboolean(L, ok);
    return 1;
}
int l_attach_to(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const auto player = read_player_arg(L, 2);
    const std::string point = luaL_checkstring(L, 3);
    const bool is_hud = lua_gettop(L) >= 4 && lua_toboolean(L, 4) != 0;
    const bool ok = s->host().attach_to && s->host().attach_to(s->thing(), player, point, is_hud);
    if (ok) s->set_attachment(WearAttachment{.player = player, .point = point, .is_hud = is_hud});
    lua_pushboolean(L, ok);
    return 1;
}
int l_detach(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    s->set_attachment(std::nullopt);
    if (s->host().detach) s->host().detach(s->thing());
    return 0;
}
int l_save(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const std::string key = luaL_checkstring(L, 2);
    const auto val = ScriptBindings::read_value(L, 3);
    if (!val) luaL_error(L, "save() value must be boolean, number, or string");
    if (s->host().save_value) s->host().save_value(s->thing(), key, *val);
    return 0;
}
int l_saved(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const std::string key = luaL_checkstring(L, 2);
    if (s->host().load_value) {
        if (const auto val = s->host().load_value(s->thing(), key)) {
            ScriptBindings::push_value(L, *val);
            return 1;
        }
    }
    lua_pushvalue(L, 3);
    return 1;
}
int l_set_physical(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const auto hold = lua_toboolean(L, 2) != 0 ? things::Hold::Loose : things::Hold::Fixed;
    lua_pushboolean(L, s->host().set_hold && s->host().set_hold(s->thing(), hold));
    return 1;
}
int l_set_collidable(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const bool on = lua_toboolean(L, 2) != 0;
    const auto cur = s->host().get_hold ? s->host().get_hold(s->thing()) : things::Hold::Fixed;
    const auto next = on ? (cur == things::Hold::Loose ? things::Hold::Loose : things::Hold::Fixed)
                         : things::Hold::Phantom;
    lua_pushboolean(L, s->host().set_hold && s->host().set_hold(s->thing(), next));
    return 1;
}
int l_is_physical(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    lua_pushboolean(L, s->host().get_hold && s->host().get_hold(s->thing()) == things::Hold::Loose);
    return 1;
}
int l_is_collidable(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    lua_pushboolean(L, !s->host().get_hold || s->host().get_hold(s->thing()) != things::Hold::Phantom);
    return 1;
}
int l_position(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const auto p = s->host().get_position ? s->host().get_position(s->thing()) : ScriptVec3{};
    lua_pushnumber(L, p.x); lua_pushnumber(L, p.y); lua_pushnumber(L, p.z);
    return 3;
}
int l_velocity(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const auto v = s->host().get_velocity ? s->host().get_velocity(s->thing()) : ScriptVec3{};
    lua_pushnumber(L, v.x); lua_pushnumber(L, v.y); lua_pushnumber(L, v.z);
    return 3;
}
int l_set_velocity(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const ScriptVec3 v{luaL_checknumber(L, 2), luaL_checknumber(L, 3), luaL_checknumber(L, 4)};
    lua_pushboolean(L, is_finite_vec(v) && s->host().set_velocity && s->host().set_velocity(s->thing(), v));
    return 1;
}
int l_apply_impulse(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const ScriptVec3 v{luaL_checknumber(L, 2), luaL_checknumber(L, 3), luaL_checknumber(L, 4)};
    lua_pushboolean(L, is_finite_vec(v) && s->host().apply_impulse && s->host().apply_impulse(s->thing(), v));
    return 1;
}
int l_apply_force(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const ScriptVec3 v{luaL_checknumber(L, 2), luaL_checknumber(L, 3), luaL_checknumber(L, 4)};
    lua_pushboolean(L, is_finite_vec(v) && s->host().apply_force && s->host().apply_force(s->thing(), v));
    return 1;
}
int l_players_near(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const double radius = luaL_optnumber(L, 2, 16.0);
    lua_newtable(L);
    if (s->host().players_near && std::isfinite(radius) && radius > 0.0) {
        const auto list = s->host().players_near(s->thing(), radius);
        for (std::size_t i = 0; i < list.size(); ++i) {
            PlayerBindings::push(L, list[i].id);
            lua_rawseti(L, -2, static_cast<int>(i + 1));
        }
    }
    return 1;
}
int l_wearer(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    if (!s->attachment()) { lua_pushnil(L); return 1; }
    PlayerBindings::push(L, s->attachment()->player);
    return 1;
}

constexpr luaL_Reg kMethods[] = {
    {"moveTo", l_move_to}, {"turnTo", l_turn_to}, {"spin", l_spin}, {"open", l_open},
    {"close", l_close}, {"setColor", l_set_color}, {"light", l_light}, {"setText", l_set_text},
    {"playSound", l_play_sound}, {"addOption", l_add_option}, {"setNear", l_set_near},
    {"give", l_give}, {"attachTo", l_attach_to}, {"detach", l_detach}, {"save", l_save},
    {"saved", l_saved}, {"setPhysical", l_set_physical}, {"setCollidable", l_set_collidable},
    {"isPhysical", l_is_physical}, {"isCollidable", l_is_collidable}, {"position", l_position},
    {"velocity", l_velocity}, {"setVelocity", l_set_velocity}, {"applyImpulse", l_apply_impulse},
    {"applyForce", l_apply_force}, {"playersNear", l_players_near}, {"wearer", l_wearer},
    {nullptr, nullptr},
};

}  // namespace

void ObjectBindings::register_metatable(lua_State* L) {
    luaL_newmetatable(L, kMeta);
    lua_newtable(L);
    luaL_register(L, nullptr, kMethods);
    ControlBindings::register_methods(L);
    PartBindings::register_methods(L);
    InteractBindings::register_methods(L);
    lua_setfield(L, -2, "__index");
    lua_setreadonly(L, -1, 1);
    lua_pop(L, 1);
}

void ObjectBindings::push_global(lua_State* L) {
    lua_newuserdata(L, 1);
    luaL_getmetatable(L, kMeta);
    lua_setmetatable(L, -2);
    lua_setglobal(L, "object");
}

}  // namespace vw::scripting
