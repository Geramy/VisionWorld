#pragma once

#include <Luau/Ast.h>

#include <string_view>
#include <unordered_set>

namespace vw::scripting::detail {

struct CallTarget {
    std::string_view receiver;
    std::string_view method;
};

[[nodiscard]] inline CallTarget call_target(const Luau::AstExprCall* call) {
    if (const auto* g = call->func->as<Luau::AstExprGlobal>()) { return {{}, g->name.value}; }
    if (const auto* l = call->func->as<Luau::AstExprLocal>()) { return {{}, l->local->name.value}; }
    if (const auto* idx = call->func->as<Luau::AstExprIndexName>()) {
        std::string_view recv;
        if (const auto* g = idx->expr->as<Luau::AstExprGlobal>()) { recv = g->name.value; }
        else if (const auto* l = idx->expr->as<Luau::AstExprLocal>()) { recv = l->local->name.value; }
        return {recv, idx->index.value};
    }
    return {};
}

[[nodiscard]] inline bool contains_shared_read(Luau::AstNode* node,
                                               const std::unordered_set<const Luau::AstLocal*>& shared,
                                               bool reject_index_expr = false) {
    struct Finder : Luau::AstVisitor {
        Finder(const std::unordered_set<const Luau::AstLocal*>& locals, bool reject)
            : shared_locals(locals), reject_index(reject) {}
        const std::unordered_set<const Luau::AstLocal*>& shared_locals;
        bool reject_index = false;
        bool found_shared = false;
        bool found_index = false;
        bool visit(Luau::AstExprLocal* expr) override {
            if (shared_locals.contains(expr->local)) { found_shared = true; }
            return true;
        }
        bool visit(Luau::AstExprIndexExpr*) override {
            if (reject_index) { found_index = true; }
            return true;
        }
    };
    Finder finder(shared, reject_index_expr);
    node->visit(&finder);
    return finder.found_shared && !(reject_index_expr && finder.found_index);
}

[[nodiscard]] inline bool body_has_wait(Luau::AstStatBlock* body) {
    struct WaitFinder : Luau::AstVisitor {
        bool found = false;
        bool visit(Luau::AstExprCall* call) override {
            if (call_target(call).method == "wait") { found = true; }
            return !found;
        }
    };
    WaitFinder finder;
    body->visit(&finder);
    return finder.found;
}

}  // namespace vw::scripting::detail
