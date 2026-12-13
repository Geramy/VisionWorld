#pragma once

#include <cstdint>

namespace vw::nature {

/// How likely the next bit of one kind is 0, from the bits of that kind before it.
struct BitChance {
    static constexpr int kBits = 12;

    void learn(bool bit) {
        constexpr auto kSpeed = 5;
        if (bit) {
            zero = static_cast<std::uint16_t>(zero - (zero >> kSpeed));
        } else {
            zero = static_cast<std::uint16_t>(zero + (((1U << kBits) - zero) >> kSpeed));
        }
    }

    std::uint16_t zero = 1U << (kBits - 1);
};

}  // namespace vw::nature
