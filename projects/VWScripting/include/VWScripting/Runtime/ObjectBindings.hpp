#pragma once

struct lua_State;

namespace vw::scripting {

/// Registers the `object` userdata metatable (presentation, storage, wear attachment,
/// nearby-player lookup, and VWPhysics controls).
class ObjectBindings {
public:
    static constexpr const char* kMeta = "vw.Object";

    static void register_metatable(lua_State* L);
    static void push_global(lua_State* L);
};

}  // namespace vw::scripting
