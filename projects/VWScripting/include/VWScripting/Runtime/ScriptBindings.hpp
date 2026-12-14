#pragma once

#include <VWScripting/Core/ScriptTypes.hpp>

struct lua_State;

namespace vw::scripting {

class ScriptInstance;

/// Registers the Vision World Luau API (`object`, `Player`, `Timer`, time/message globals,
/// physics controls, and worn-item-gated player controls) into a script's environment.
class ScriptBindings {
public:
    static constexpr const char* kObjectMeta = "vw.Object";
    static constexpr const char* kPlayerMeta = "vw.Player";
    static constexpr const char* kTimerMeta = "vw.Timer";

    /// Installs metatables and globals into `instance`'s sandbox. Must run once per instance.
    static void install(ScriptInstance& instance);

    /// Pushes a `Player` userdata onto `L`.
    static void push_player(lua_State* L, PlayerId player);
    /// Pushes a `ScriptValue` (bool, number, or string) onto `L`.
    static void push_value(lua_State* L, const ScriptValue& value);
    /// Reads a `ScriptValue` from `L` at `index`, or returns nullopt for unsupported types.
    [[nodiscard]] static std::optional<ScriptValue> read_value(lua_State* L, int index);
    /// Retrieves the owning `ScriptInstance` from any Luau thread in its VM.
    [[nodiscard]] static ScriptInstance* owner_of(lua_State* L);
};

}  // namespace vw::scripting
