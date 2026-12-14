#include <VWScripting/Sandbox/ScriptSandbox.hpp>

#include <Luau/CodeGen.h>
#include <lua.h>
#include <lualib.h>

#include <cstdlib>

namespace vw::scripting {
namespace {

constexpr const char* kStrippedGlobals[] = {
    "os",      "io",       "debug",    "coroutine", "collectgarbage",
    "getfenv", "setfenv",  "require",  "dofile",    "loadfile",
    "load",    "loadstring", "newproxy",
};

}  // namespace

ScriptSandbox::ScriptSandbox(ScriptLimits limits) : limits_(limits) {
    state_ = lua_newstate(&ScriptSandbox::alloc, this);
    if (state_ == nullptr) {
        return;
    }
    lua_setthreaddata(state_, this);
    luaL_openlibs(state_);
    strip_unsafe_globals();
    luaL_sandbox(state_);

    if (Luau::CodeGen::isSupported()) {
        Luau::CodeGen::create(state_);
        has_codegen_ = true;
    }
    lua_callbacks(state_)->interrupt = &ScriptSandbox::interrupt;
}

ScriptSandbox::~ScriptSandbox() {
    if (state_ != nullptr) {
        lua_close(state_);
        state_ = nullptr;
    }
}

void ScriptSandbox::compile_native(lua_State* thread, int stack_index) {
    if (has_codegen_ && thread != nullptr) {
        static_cast<void>(
            Luau::CodeGen::compile(thread, stack_index, Luau::CodeGen::CompilationOptions{}));
    }
}

void* ScriptSandbox::alloc(void* ud, void* ptr, std::size_t osize, std::size_t nsize) {
    auto* self = static_cast<ScriptSandbox*>(ud);
    if (nsize == 0) {
        if (ptr != nullptr) {
            self->memory_used_ = self->memory_used_ >= osize ? self->memory_used_ - osize : 0;
            std::free(ptr);
        }
        return nullptr;
    }
    const std::size_t old_bytes = ptr != nullptr ? osize : 0;
    const std::size_t next_bytes = self->memory_used_ - old_bytes + nsize;
    if (next_bytes > self->limits_.max_memory_bytes) {
        return nullptr;
    }
    void* next = std::realloc(ptr, nsize);
    if (next != nullptr) {
        self->memory_used_ = next_bytes;
    }
    return next;
}

void ScriptSandbox::interrupt(lua_State* L, int gc) {
    if (gc >= 0) {
        return;
    }
    auto* main = lua_mainthread(L);
    auto* self = static_cast<ScriptSandbox*>(lua_getthreaddata(main));
    if (self == nullptr) {
        return;
    }
    if (++self->interrupt_steps_ >= self->limits_.max_interrupt_steps) {
        luaL_error(L, "script exceeded CPU budget");
    }
}

void ScriptSandbox::strip_unsafe_globals() {
    for (const char* name : kStrippedGlobals) {
        lua_pushnil(state_);
        lua_setglobal(state_, name);
    }
}

}  // namespace vw::scripting
