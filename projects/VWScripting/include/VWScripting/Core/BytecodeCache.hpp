#pragma once

#include <VWScripting/Core/ScriptTypes.hpp>
#include <VWShared/Core/Sha256.hpp>

#include <cstddef>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <variant>

namespace vw::scripting {

/// Compiles Luau source once per content hash so many objects running the same script share
/// one immutable bytecode buffer.
class BytecodeCache {
public:
    struct Compiled {
        Sha256::Digest hash{};
        std::string bytecode;
    };

    using Result = std::variant<std::shared_ptr<const Compiled>, ScriptError>;

    /// Compiles `source` or returns the already-cached bytecode for its SHA-256 digest.
    [[nodiscard]] Result compile(std::string_view source);

    [[nodiscard]] std::size_t size() const { return entries_.size(); }
    void clear() { entries_.clear(); }

private:
    std::map<Sha256::Digest, std::shared_ptr<const Compiled>> entries_;
};

}  // namespace vw::scripting
