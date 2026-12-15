#include <VWScripting/Runtime/InteractBindings.hpp>

#include <VWScripting/Runtime/PlayerBindings.hpp>
#include <VWScripting/Runtime/ScriptBindings.hpp>
#include <VWScripting/Runtime/ScriptInstance.hpp>

#include <lua.h>
#include <lualib.h>

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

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

std::string field_string(lua_State* L, int tbl, const char* key, const char* fallback = "") {
    lua_getfield(L, tbl, key);
    std::string out = lua_isstring(L, -1) ? lua_tostring(L, -1) : fallback;
    lua_pop(L, 1);
    return out;
}

float field_float(lua_State* L, int tbl, const char* key, float fallback) {
    lua_getfield(L, tbl, key);
    float out = fallback;
    if (lua_isnumber(L, -1)) {
        const double v = lua_tonumber(L, -1);
        if (std::isfinite(v)) { out = static_cast<float>(v); }
    }
    lua_pop(L, 1);
    return out;
}

int l_set_menu(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    luaL_checktype(L, 2, LUA_TTABLE);
    std::vector<things::ThingMenuOption> options;
    const int n = lua_objlen(L, 2);
    for (int i = 1; i <= n && options.size() < things::kMaxMenuOptions; ++i) {
        lua_rawgeti(L, 2, i);
        if (lua_istable(L, -1)) {
            const int t = lua_gettop(L);
            std::string id = field_string(L, t, "id");
            std::string label = field_string(L, t, "label");
            std::string symbol = field_string(L, t, "symbol", "hand.tap");
            if (label.empty()) { label = id; }
            if (id.empty()) { id = label; }
            if (!id.empty()) {
                options.push_back({std::move(id), std::move(label), std::move(symbol)});
            }
        } else if (lua_isstring(L, -1)) {
            const std::string text = lua_tostring(L, -1);
            if (!text.empty()) { options.push_back({text, text, "hand.tap"}); }
        }
        lua_pop(L, 1);
    }
    if (s->host().set_menu) { s->host().set_menu(s->thing(), options); }
    return 0;
}

int l_add_menu_option(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const std::string id = luaL_checkstring(L, 2);
    const std::string label = luaL_optstring(L, 3, id.c_str());
    const std::string symbol = luaL_optstring(L, 4, "hand.tap");
    const bool ok = s->host().add_menu_option &&
                    s->host().add_menu_option(s->thing(), {id, label, symbol});
    lua_pushboolean(L, ok);
    return 1;
}

int l_clear_menu(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    if (s->host().set_menu) { s->host().set_menu(s->thing(), {}); }
    return 0;
}

int l_on_menu_action(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    luaL_checktype(L, 2, LUA_TFUNCTION);
    lua_pushvalue(L, 2);
    const int ref = lua_ref(L, -1);
    lua_pop(L, 1);
    s->register_menu_action(ref);
    return 0;
}

int l_add_seat(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const std::string id = luaL_checkstring(L, 2);
    const double ox = luaL_checknumber(L, 3);
    const double oy = luaL_checknumber(L, 4);
    const double oz = luaL_checknumber(L, 5);
    const double yaw = luaL_optnumber(L, 6, 0.0);
    const bool ok = std::isfinite(ox + oy + oz + yaw) && s->host().add_seat &&
                    s->host().add_seat(s->thing(), {id, static_cast<float>(ox),
                                                    static_cast<float>(oy), static_cast<float>(oz),
                                                    static_cast<float>(yaw), PlayerId{}});
    lua_pushboolean(L, ok);
    return 1;
}

int l_clear_seats(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    if (s->host().clear_seats) { s->host().clear_seats(s->thing()); }
    return 0;
}

int l_sit(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const auto player = PlayerBindings::check(L, 2);
    const std::string wanted = lua_gettop(L) >= 3 && !lua_isnil(L, 3) ? luaL_checkstring(L, 3) : "";
    if (!s->host().sit_player) { lua_pushnil(L); return 1; }
    const auto assigned = s->host().sit_player(s->thing(), player, wanted);
    if (!assigned) { lua_pushnil(L); return 1; }
    lua_pushlstring(L, assigned->data(), assigned->size());
    return 1;
}

int l_stand(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const auto player = PlayerBindings::check(L, 2);
    const bool ok = s->host().stand_player && s->host().stand_player(s->thing(), player);
    lua_pushboolean(L, ok);
    return 1;
}

int l_get_seats(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    lua_newtable(L);
    if (s->host().get_seats) {
        const auto seats = s->host().get_seats(s->thing());
        for (std::size_t i = 0; i < seats.size(); ++i) {
            lua_newtable(L);
            lua_pushlstring(L, seats[i].id.data(), seats[i].id.size());
            lua_setfield(L, -2, "id");
            lua_pushnumber(L, seats[i].ox); lua_setfield(L, -2, "x");
            lua_pushnumber(L, seats[i].oy); lua_setfield(L, -2, "y");
            lua_pushnumber(L, seats[i].oz); lua_setfield(L, -2, "z");
            lua_pushnumber(L, seats[i].yaw_deg); lua_setfield(L, -2, "yaw");
            if (seats[i].occupant != PlayerId{}) {
                PlayerBindings::push(L, seats[i].occupant);
                lua_setfield(L, -2, "occupant");
            }
            lua_rawseti(L, -2, static_cast<int>(i + 1));
        }
    }
    return 1;
}

int l_add_control(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const auto sel = read_part_selector(L, 2);
    const std::string mode_str = luaL_optstring(L, 3, "joystick");
    things::PartControl ctrl{};
    ctrl.part_id = sel.id;
    if (mode_str == "lever") {
        ctrl.mode = things::PartControlMode::Lever;
        ctrl.min_x = 0.0F; ctrl.max_x = -40.0F; ctrl.min_y = 0.0F; ctrl.max_y = 0.0F;
    } else if (mode_str == "dial") {
        ctrl.mode = things::PartControlMode::Dial;
        ctrl.min_x = -135.0F; ctrl.max_x = 135.0F; ctrl.min_y = 0.0F; ctrl.max_y = 0.0F;
    }
    if (lua_gettop(L) >= 4 && lua_istable(L, 4)) {
        ctrl.min_x = field_float(L, 4, "minX", ctrl.min_x);
        ctrl.max_x = field_float(L, 4, "maxX", ctrl.max_x);
        ctrl.min_y = field_float(L, 4, "minY", ctrl.min_y);
        ctrl.max_y = field_float(L, 4, "maxY", ctrl.max_y);
        ctrl.reach = field_float(L, 4, "reach", ctrl.reach);
    }
    const bool ok = s->host().add_control && s->host().add_control(s->thing(), sel.name, ctrl);
    lua_pushboolean(L, ok);
    return 1;
}

int l_clear_controls(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    if (s->host().clear_controls) { s->host().clear_controls(s->thing()); }
    return 0;
}

int l_on_control(lua_State* L) {
    auto* s = ScriptBindings::owner_of(L);
    const auto sel = read_part_selector(L, 2);
    luaL_checktype(L, 3, LUA_TFUNCTION);
    lua_pushvalue(L, 3);
    const int ref = lua_ref(L, -1);
    lua_pop(L, 1);
    s->register_part_control(sel.name, sel.id, ref);
    return 0;
}

constexpr luaL_Reg kInteractMethods[] = {
    {"setMenu", l_set_menu},
    {"addMenuOption", l_add_menu_option},
    {"clearMenu", l_clear_menu},
    {"onMenuAction", l_on_menu_action},
    {"addSeat", l_add_seat},
    {"clearSeats", l_clear_seats},
    {"sit", l_sit},
    {"stand", l_stand},
    {"getSeats", l_get_seats},
    {"addControl", l_add_control},
    {"clearControls", l_clear_controls},
    {"onControl", l_on_control},
    {nullptr, nullptr},
};

}  // namespace

void InteractBindings::register_methods(lua_State* L) { luaL_register(L, nullptr, kInteractMethods); }

}  // namespace vw::scripting
