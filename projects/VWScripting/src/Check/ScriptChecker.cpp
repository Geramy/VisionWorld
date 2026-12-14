#include <VWScripting/Check/ScriptChecker.hpp>
#include "ScriptAstHelp.hpp"
#include "ScriptPoints.hpp"

#include <Luau/Ast.h>
#include <Luau/Compiler.h>
#include <Luau/Parser.h>

#include <algorithm>
#include <string>
#include <tuple>
#include <unordered_map>
#include <unordered_set>

namespace vw::scripting {
namespace {

using detail::body_has_wait;
using detail::call_target;
using detail::contains_shared_read;

int line_of(const Luau::Location& loc) { return static_cast<int>(loc.begin.line) + 1; }
int col_of(const Luau::Location& loc) { return static_cast<int>(loc.begin.column) + 1; }

bool is_yielding_call(std::string_view method) {
    return method == "wait" || method == "attachTo" || method == "showHud";
}

bool is_readonly_method(std::string_view method) {
    return method == "id" || method == "name" || method == "isOwner" || method == "isFriend";
}

class WorldRulePass : public Luau::AstVisitor {
public:
    WorldRulePass(const std::unordered_set<const Luau::AstLocal*>& shared,
                  const std::unordered_map<std::string_view, Luau::AstExprFunction*>& funcs,
                  std::vector<ScriptDiagnostic>& out)
        : shared_(shared), funcs_(funcs), out_(out) {}

    void check_function(Luau::AstExprFunction* fn) {
        stale_line_ = 0;
        has_guard_before_attach_ = false;
        fn->body->visit(this);
    }

    bool visit(Luau::AstExprFunction*) override { return false; }

    bool visit(Luau::AstStatIf* node) override {
        node->condition->visit(this);
        if (checks_shared(node->condition)) {
            stale_line_ = 0;
            if (contains_shared_read(node->condition, shared_, true)) {
                has_guard_before_attach_ = true;
            }
        }
        const int saved_stale = stale_line_;
        node->thenbody->visit(this);
        const int after_then = stale_line_;
        if (node->elsebody != nullptr) {
            stale_line_ = saved_stale;
            node->elsebody->visit(this);
            stale_line_ = std::max(after_then, stale_line_);
        }
        return false;
    }

    bool visit(Luau::AstStatWhile* node) override {
        if (const auto* b = node->condition->as<Luau::AstExprConstantBool>();
            b != nullptr && b->value && !body_has_wait(node->body)) {
            warn("W005", node->location, "Endless `while true` loop without `wait()`.");
        }
        for (int pass = 0; pass < 2; ++pass) {
            node->condition->visit(this);
            if (checks_shared(node->condition)) { stale_line_ = 0; }
            node->body->visit(this);
        }
        if (checks_shared(node->condition)) { stale_line_ = 0; }
        return false;
    }

    bool visit(Luau::AstExprCall* call) override {
        for (Luau::AstExpr* arg : call->args) { arg->visit(this); }
        const auto [recv, method] = call_target(call);
        if ((recv == "object" || recv == "player") && !is_readonly_method(method) && stale_line_ > 0) {
            warn("W001", call->location,
                 "`" + std::string{recv} + ":" + std::string{method} + "` runs after the wait on line " +
                     std::to_string(stale_line_) +
                     " without re-checking shared state (someone may have left or taken it off).");
            stale_line_ = 0;
        }
        if (method == "attachTo") {
            saw_attach_ = true;
            if (first_attach_line_ == 0) { first_attach_line_ = line_of(call->location); }
            if (!has_guard_before_attach_) {
                warn("W003", call->location,
                     "This object can be worn by only one player, but nothing checks a shared flag before `attachTo`.");
            }
            if (call->args.size >= 2) {
                if (const auto* s = call->args.data[1]->as<Luau::AstExprConstantString>()) {
                    std::string_view pt{s->value.data, s->value.size};
                    if (!ScriptChecker::is_known_body_point(pt)) {
                        warn("W004", call->location, "Unknown body attachment point `" + std::string{pt} + "`.");
                    }
                }
            }
        } else if (method == "showHud" && call->args.size >= 1) {
            if (const auto* s = call->args.data[0]->as<Luau::AstExprConstantString>()) {
                std::string_view pt{s->value.data, s->value.size};
                if (!ScriptChecker::is_known_hud_point(pt)) {
                    warn("W004", call->location, "Unknown HUD point `" + std::string{pt} + "`.");
                }
            }
        }
        if (is_yielding_call(method)) { stale_line_ = line_of(call->location); }
        return false;
    }

    [[nodiscard]] bool saw_attach() const { return saw_attach_; }
    [[nodiscard]] int first_attach_line() const { return first_attach_line_; }

private:
    bool checks_shared(Luau::AstExpr* cond) const {
        if (contains_shared_read(cond, shared_)) { return true; }
        struct HelperCall : Luau::AstVisitor {
            HelperCall(const std::unordered_set<const Luau::AstLocal*>& locals,
                       const std::unordered_map<std::string_view, Luau::AstExprFunction*>& fns)
                : shared_locals(locals), fn_map(fns) {}
            const std::unordered_set<const Luau::AstLocal*>& shared_locals;
            const std::unordered_map<std::string_view, Luau::AstExprFunction*>& fn_map;
            bool ok = false;
            bool visit(Luau::AstExprCall* c) override {
                const auto it = fn_map.find(call_target(c).method);
                if (it != fn_map.end() && contains_shared_read(it->second->body, shared_locals)) { ok = true; }
                return !ok;
            }
        };
        HelperCall check(shared_, funcs_);
        cond->visit(&check);
        return check.ok;
    }

    void warn(std::string code, const Luau::Location& loc, std::string msg) {
        out_.push_back({ScriptDiagnostic::Severity::Warning, std::move(code), line_of(loc), col_of(loc),
                        std::move(msg)});
    }

    const std::unordered_set<const Luau::AstLocal*>& shared_;
    const std::unordered_map<std::string_view, Luau::AstExprFunction*>& funcs_;
    std::vector<ScriptDiagnostic>& out_;
    int stale_line_ = 0;
    bool has_guard_before_attach_ = false;
    bool saw_attach_ = false;
    int first_attach_line_ = 0;
};

}  // namespace

bool ScriptChecker::is_known_body_point(std::string_view name) { return detail::is_body_point(name); }
bool ScriptChecker::is_known_hud_point(std::string_view name) { return detail::is_hud_point(name); }

bool ScriptChecker::has_errors(const std::vector<ScriptDiagnostic>& diagnostics) {
    return std::ranges::any_of(diagnostics, [](const ScriptDiagnostic& d) {
        return d.severity == ScriptDiagnostic::Severity::Error;
    });
}

std::vector<ScriptDiagnostic> ScriptChecker::check(std::string_view source) {
    std::vector<ScriptDiagnostic> out;
    Luau::Allocator allocator;
    Luau::AstNameTable names(allocator);
    const auto parsed = Luau::Parser::parse(source.data(), source.size(), names, allocator);
    for (const auto& err : parsed.errors) {
        out.push_back({ScriptDiagnostic::Severity::Error, "E001", line_of(err.getLocation()),
                       col_of(err.getLocation()), err.getMessage()});
    }
    if (!out.empty() || parsed.root == nullptr) {
        return out;
    }

    Luau::CompileOptions opts{};
    opts.optimizationLevel = 1;
    opts.debugLevel = 1;
    const std::string bc = Luau::compile(std::string{source}, opts);
    if (!bc.empty() && bc[0] == '\0') {
        out.push_back({ScriptDiagnostic::Severity::Error, "E002", 1, 1, bc.substr(1)});
        return out;
    }

    std::unordered_set<const Luau::AstLocal*> shared;
    std::unordered_map<std::string_view, Luau::AstExprFunction*> funcs;
    for (Luau::AstStat* stat : parsed.root->body) {
        if (const auto* loc = stat->as<Luau::AstStatLocal>()) {
            for (Luau::AstLocal* v : loc->vars) { shared.insert(v); }
        } else if (const auto* lf = stat->as<Luau::AstStatLocalFunction>()) {
            funcs.emplace(lf->name->name.value, lf->func);
        } else if (const auto* gf = stat->as<Luau::AstStatFunction>()) {
            if (const auto* g = gf->name->as<Luau::AstExprGlobal>()) {
                funcs.emplace(g->name.value, gf->func);
            }
        }
    }

    WorldRulePass pass(shared, funcs, out);
    for (const auto& [name, fn] : funcs) { pass.check_function(fn); }
    if (pass.saw_attach() && !funcs.contains("onDetach")) {
        out.push_back({ScriptDiagnostic::Severity::Warning, "W002", pass.first_attach_line(), 1,
                       "`attachTo` without `onDetach`: the player can take the object off at any time."});
    }

    std::ranges::sort(out, [](const ScriptDiagnostic& a, const ScriptDiagnostic& b) {
        return std::tie(a.line, a.column, a.code, a.message) <
               std::tie(b.line, b.column, b.code, b.message);
    });
    return out;
}

}  // namespace vw::scripting
