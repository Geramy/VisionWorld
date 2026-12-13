#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace vw::publicworld {

/// SHA-256 as in FIPS 180-4, as neither the app nor the server has a library for it here.
class Sha256 {
public:
    using Hash = std::array<std::uint8_t, 32>;

    [[nodiscard]] static Hash of(std::span<const std::uint8_t> bytes);

private:
    static constexpr std::size_t kBlock = 64;

    static void take_in(std::array<std::uint32_t, 8>& state,
                        std::span<const std::uint8_t, kBlock> block);
};

}  // namespace vw::publicworld
