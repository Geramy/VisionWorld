#pragma once

#include <VWShared/Land/LandOption.hpp>

#include <cstdint>

namespace vw::land {

class LandOptions {
public:
    [[nodiscard]] static constexpr LandOptions from_bits(std::uint16_t bits) {
        LandOptions options;
        options.bits_ = bits;
        return options;
    }

    constexpr void add(LandOption option) {
        bits_ = static_cast<std::uint16_t>(bits_ | bit(option));
    }

    [[nodiscard]] constexpr std::uint16_t bits() const { return bits_; }
    [[nodiscard]] constexpr bool empty() const { return bits_ == 0; }
    [[nodiscard]] constexpr bool contains(LandOption option) const {
        return (bits_ & bit(option)) != 0;
    }
    [[nodiscard]] constexpr bool operator==(const LandOptions&) const = default;

private:
    [[nodiscard]] static constexpr std::uint16_t bit(LandOption option) {
        return static_cast<std::uint16_t>(1U << static_cast<unsigned>(option));
    }

    std::uint16_t bits_ = 0;
};

}  // namespace vw::land
