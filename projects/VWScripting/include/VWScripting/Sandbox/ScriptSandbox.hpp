#pragma once

#include <VWScripting/Core/ScriptTypes.hpp>

#include <cstddef>
#include <cstdint>

struct lua_State;

namespace vw::scripting {

/// Owns a hardened Luau VM state with a memory-capped allocator, stripped unsafe libraries,
/// read-only global sandbox, optional native CodeGen, and a per-slice CPU watchdog interrupt.
class ScriptSandbox {
public:
    explicit ScriptSandbox(ScriptLimits limits = {});
    ~ScriptSandbox();

    ScriptSandbox(const ScriptSandbox&) = delete;
    ScriptSandbox& operator=(const ScriptSandbox&) = delete;

    /// Resets the per-call CPU budget before entering Luau code.
    void reset_budget() { interrupt_steps_ = 0; }
    /// Compiles the function at `stack_index` on `thread` with Luau native CodeGen when supported.
    void compile_native(lua_State* thread, int stack_index);

    [[nodiscard]] lua_State* state() const { return state_; }
    [[nodiscard]] const ScriptLimits& limits() const { return limits_; }
    [[nodiscard]] std::size_t memory_used() const { return memory_used_; }
    [[nodiscard]] bool has_native_codegen() const { return has_codegen_; }
    [[nodiscard]] bool budget_exceeded() const {
        return interrupt_steps_ >= limits_.max_interrupt_steps;
    }

private:
    static void* alloc(void* ud, void* ptr, std::size_t osize, std::size_t nsize);
    static void interrupt(lua_State* L, int gc);
    void strip_unsafe_globals();

    ScriptLimits limits_;
    std::size_t memory_used_ = 0;
    std::uint32_t interrupt_steps_ = 0;
    bool has_codegen_ = false;
    lua_State* state_ = nullptr;
};

}  // namespace vw::scripting
