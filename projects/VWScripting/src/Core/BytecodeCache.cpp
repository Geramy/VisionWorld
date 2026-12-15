#include <VWScripting/Core/BytecodeCache.hpp>

#include <Luau/Compiler.h>

#include <cstdint>
#include <span>

namespace vw::scripting {
namespace {

/// Parses the line number from a Luau compiler error message like ":3: Expected ...".
int parse_error_line(std::string_view message) {
    const auto first = message.find(':');
    if (first == std::string_view::npos) {
        return 0;
    }
    const auto second = message.find(':', first + 1);
    if (second == std::string_view::npos || second <= first + 1) {
        return 0;
    }
    int line = 0;
    for (std::size_t i = first + 1; i < second; ++i) {
        const char ch = message[i];
        if (ch < '0' || ch > '9') {
            return 0;
        }
        line = line * 10 + (ch - '0');
    }
    return line;
}

}  // namespace

BytecodeCache::Result BytecodeCache::compile(std::string_view source) {
    const auto bytes = std::as_bytes(std::span{source.data(), source.size()});
    const auto digest = Sha256::of(bytes);
    if (const auto found = entries_.find(digest); found != entries_.end()) {
        return found->second;
    }

    Luau::CompileOptions options{};
    options.optimizationLevel = 2;
    options.debugLevel = 1;
    std::string bytecode = Luau::compile(std::string{source}, options);
    // Luau encodes compiler errors as a leading NUL byte followed by the error string.
    if (!bytecode.empty() && bytecode[0] == '\0') {
        const std::string error = bytecode.substr(1);
        return ScriptError{.line = parse_error_line(error), .message = error};
    }

    auto compiled = std::make_shared<Compiled>(Compiled{.hash = digest, .bytecode = std::move(bytecode)});
    entries_.emplace(digest, compiled);
    return compiled;
}

}  // namespace vw::scripting
