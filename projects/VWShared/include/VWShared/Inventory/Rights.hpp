#pragma once

#include <cstdint>

namespace vw::inventory {

/// What an owner may do with an item. Values are stored and part of the protocol.
enum class Right : std::uint8_t { Copy = 1, Change = 2, GiveAway = 4 };

class Rights {
public:
    constexpr Rights() = default;
    constexpr Rights(Right right) : bits_(static_cast<std::uint8_t>(right)) {}

    [[nodiscard]] static constexpr Rights all() { return from_bits(kAll); }
    /// Bits that stand for nothing are left out.
    [[nodiscard]] static constexpr Rights from_bits(std::uint8_t bits) {
        Rights rights;
        rights.bits_ = bits & kAll;
        return rights;
    }

    [[nodiscard]] constexpr std::uint8_t bits() const { return bits_; }
    [[nodiscard]] constexpr bool include(Rights other) const { return (other.bits_ & ~bits_) == 0; }
    [[nodiscard]] constexpr Rights operator&(Rights other) const {
        return from_bits(bits_ & other.bits_);
    }
    [[nodiscard]] constexpr Rights operator|(Rights other) const {
        return from_bits(static_cast<std::uint8_t>(bits_ | other.bits_));
    }
    [[nodiscard]] constexpr bool operator==(const Rights&) const = default;

private:
    static constexpr std::uint8_t kAll = 7;

    std::uint8_t bits_ = 0;
};

}  // namespace vw::inventory
