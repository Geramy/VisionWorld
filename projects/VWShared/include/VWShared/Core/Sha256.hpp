#pragma once

#include <VWShared/Core/Bytes.hpp>

#include <array>
#include <cstdint>

namespace vw {

/// SHA-256 as in FIPS 180-4, for naming bytes after what they are.
class Sha256 {
public:
    using Digest = std::array<std::uint8_t, 32>;

    [[nodiscard]] static Digest of(ByteView bytes);

private:
    using Block = std::array<std::uint8_t, 64>;
    using State = std::array<std::uint32_t, 8>;

    static void take(State& state, const Block& block);
};

}  // namespace vw
