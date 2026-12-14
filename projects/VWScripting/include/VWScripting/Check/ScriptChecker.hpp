#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace vw::scripting {

/// Diagnostic from compiling or checking a Luau script against Vision World safety rules.
struct ScriptDiagnostic {
    enum class Severity : std::uint8_t { Error, Warning };

    Severity severity = Severity::Error;
    std::string code;
    int line = 0;
    int column = 0;
    std::string message;
};

/// Two-pass static checker for Vision World Luau scripts:
/// 1. Luau parser + compiler syntax check (blocks saving when errors exist).
/// 2. World-rules AST pass (port of tools/scripting/check_script.py): stale state after
///    wait/attachTo/showHud, attachTo without onDetach, multi-wearer guard, unknown attachment
///    or HUD point names, and endless loops without wait.
class ScriptChecker {
public:
    [[nodiscard]] static std::vector<ScriptDiagnostic> check(std::string_view source);
    [[nodiscard]] static bool has_errors(const std::vector<ScriptDiagnostic>& diagnostics);
    [[nodiscard]] static bool is_known_body_point(std::string_view name);
    [[nodiscard]] static bool is_known_hud_point(std::string_view name);
};

}  // namespace vw::scripting
