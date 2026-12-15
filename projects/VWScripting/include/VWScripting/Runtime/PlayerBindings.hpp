#pragma once

#include <VWScripting/Core/ScriptTypes.hpp>

struct lua_State;

namespace vw::scripting {

/// Registers the `Player` userdata metatable: read-only identity/position queries for any player,
/// and movement/physics/HUD controls strictly gated on that player wearing this scripted object
/// on their avatar or HUD.
class PlayerBindings {
public:
    static constexpr const char* kMeta = "vw.Player";

    static void register_metatable(lua_State* L);
    static void push(lua_State* L, PlayerId player);
    static PlayerId check(lua_State* L, int index);
};

}  // namespace vw::scripting
