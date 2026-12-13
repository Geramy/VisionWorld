#pragma once

#include <VWShared/Terrain/BitReader.hpp>
#include <VWShared/Terrain/BitWriter.hpp>

#include <cstdint>
#include <optional>
#include <span>

namespace vw {

/// Writes small numbers in few bits: the low ones as they are, and the rest as so many
/// ones and a zero.
class RiceCode {
public:
    /// The code that needs the fewest bits for all of `values`.
    [[nodiscard]] static RiceCode best_for(std::span<const std::uint32_t> values);

    /// Writes which code it is, for read_start().
    void write_start(BitWriter& writer) const { writer.write(low_bits_, kBitsForStart); }
    void write(BitWriter& writer, std::uint32_t value) const;

    /// Empty when the bytes end early, or when they name no code.
    [[nodiscard]] static std::optional<RiceCode> read_start(BitReader& reader);
    /// Empty when the bytes end early, or when the value is clearly larger than `largest`.
    [[nodiscard]] std::optional<std::uint32_t> read(BitReader& reader, std::uint32_t largest) const;

    /// Small numbers for small errors, whatever their sign.
    [[nodiscard]] static constexpr std::uint32_t folded(std::int32_t error) {
        return (static_cast<std::uint32_t>(error) << 1) ^ static_cast<std::uint32_t>(error >> 31);
    }
    [[nodiscard]] static constexpr std::int32_t unfolded(std::uint32_t value) {
        return static_cast<std::int32_t>(value >> 1) ^ -static_cast<std::int32_t>(value & 1);
    }

private:
    static constexpr unsigned kBitsForStart = 5;
    static constexpr unsigned kMostLowBits = 24;

    explicit RiceCode(unsigned low_bits) : low_bits_(low_bits) {}

    unsigned low_bits_;
};

}  // namespace vw
