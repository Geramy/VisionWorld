#pragma once

struct lua_State;

namespace vw::scripting {

/// Registers script-defined quick-tap interaction menus, multi-chair seating, and physical
/// headset hand-control bindings on the `object` metatable.
class InteractBindings {
public:
    static void register_methods(lua_State* L);
};

}  // namespace vw::scripting
