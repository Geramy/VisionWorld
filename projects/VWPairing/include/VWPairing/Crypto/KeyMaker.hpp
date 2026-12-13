#pragma once

#include <VWPairing/Crypto/Join.hpp>

#include <array>
#include <cstddef>

namespace vw::pairing {

/// HKDF with SHA-256, RFC 5869.
template <typename Crypto>
class KeyMaker {
public:
    explicit KeyMaker(const ICrypto<Crypto>& crypto) : crypto_(crypto) {}

    [[nodiscard]] Bytes32 extract(View salt, View secret) const {
        return crypto_.hmac(salt, secret);
    }

    /// The first 32 bytes of each round; `count` of them.
    template <std::size_t count>
    [[nodiscard]] std::array<Bytes32, count> expand(const Bytes32& key, View use) const {
        static_assert(count <= 255);
        std::array<Bytes32, count> out;
        Bytes before;
        for (std::size_t i = 0; i < count; ++i) {
            const std::array<std::uint8_t, 1> round{static_cast<std::uint8_t>(i + 1)};
            out[i] = crypto_.hmac(key, join(before, use, round));
            before.assign(out[i].begin(), out[i].end());
        }
        return out;
    }

private:
    const ICrypto<Crypto>& crypto_;
};

}  // namespace vw::pairing
