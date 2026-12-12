#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace vw::land {

/// Hashes ids, the public keys of people and devices, and keys that can write themselves
/// as one number with `packed()`.
struct KeyHash {
    template <typename Key>
    [[nodiscard]] std::size_t operator()(const Key& key) const {
        if constexpr (std::is_enum_v<Key>) {
            return mixed(static_cast<std::uint64_t>(key));
        } else if constexpr (requires { key.bytes; }) {
            return (*this)(key.bytes);
        } else {
            return mixed(key.packed());
        }
    }

    template <std::size_t kSize>
        requires(kSize >= sizeof(std::uint64_t))
    [[nodiscard]] std::size_t operator()(const std::array<std::uint8_t, kSize>& key) const {
        std::uint64_t start = 0;
        std::memcpy(&start, key.data(), sizeof(start));
        return mixed(start);
    }

private:
    /// The last step of SplitMix64. Ids and neighbouring cities differ in few bits.
    [[nodiscard]] static constexpr std::size_t mixed(std::uint64_t value) {
        value = (value ^ (value >> 30U)) * 0xBF58'476D'1CE4'E5B9U;
        value = (value ^ (value >> 27U)) * 0x94D0'49BB'1331'11EBU;
        return static_cast<std::size_t>(value ^ (value >> 31U));
    }
};

}  // namespace vw::land
