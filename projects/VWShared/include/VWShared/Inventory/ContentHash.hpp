#pragma once

#include <VWShared/Core/Sha256.hpp>

#include <compare>

namespace vw::inventory {

/// Names what is in an item after the bytes themselves, so equal contents are kept once.
struct ContentHash {
    [[nodiscard]] static ContentHash of(ByteView content) { return {Sha256::of(content)}; }

    [[nodiscard]] auto operator<=>(const ContentHash&) const = default;

    Sha256::Digest bytes{};
};

}  // namespace vw::inventory
