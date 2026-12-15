#pragma once

struct lua_State;

namespace vw::scripting {

/// Registers interactable, local-force/torque, constrained hand-control joint, and
/// rotorcraft flight methods onto the `object` metatable's `__index` table.
class ControlBindings {
public:
    /// Expects the `object` `__index` table on top of the Lua stack.
    static void register_methods(lua_State* L);
};

}  // namespace vw::scripting
