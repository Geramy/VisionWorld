#pragma once

struct lua_State;

namespace vw::scripting {

/// Registers named-part click handlers, procedural part controls, and attached GLB animation
/// methods on the `object` metatable.
class PartBindings {
public:
    static void register_methods(lua_State* L);
};

}  // namespace vw::scripting
