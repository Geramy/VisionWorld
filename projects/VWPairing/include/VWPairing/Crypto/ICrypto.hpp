#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace vw::pairing {

using Bytes = std::vector<std::uint8_t>;
using Bytes32 = std::array<std::uint8_t, 32>;
using View = std::span<const std::uint8_t>;

struct KeyPair {
    Bytes32 secret;
    Bytes32 open;
};

/// What pairing needs from the system's cryptography. Nothing here is our own.
template <typename Derived>
class ICrypto {
public:
    [[nodiscard]] Bytes32 random() const { return self().do_random(); }
    /// For X25519.
    [[nodiscard]] KeyPair make_keys() const { return self().do_make_keys(); }
    /// Empty when the other key is one that gives everybody the same result.
    [[nodiscard]] std::optional<Bytes32> agree(const Bytes32& secret, const Bytes32& open) const {
        const auto shared = self().do_agree(secret, open);
        return shared && *shared != Bytes32{} ? shared : std::nullopt;
    }
    [[nodiscard]] Bytes32 sha256(View data) const { return self().do_sha256(data); }
    [[nodiscard]] Bytes32 hmac(View key, View data) const { return self().do_hmac(key, data); }
    /// Takes as long for a wrong one as for the right one.
    [[nodiscard]] bool is_hmac(View key, View data, const Bytes32& expected) const {
        return self().do_is_hmac(key, data, expected);
    }
    /// ChaCha20-Poly1305 with the number as Noise counts it. The last 16 bytes are the tag.
    [[nodiscard]] Bytes seal(const Bytes32& key, std::uint64_t number, View also, View text) const {
        return self().do_seal(key, number, also, text);
    }
    /// Empty when anything about it is wrong.
    [[nodiscard]] std::optional<Bytes> open(const Bytes32& key, std::uint64_t number, View also,
                                            View sealed) const {
        return self().do_open(key, number, also, sealed);
    }

private:
    friend Derived;
    ICrypto() = default;

    [[nodiscard]] const Derived& self() const { return static_cast<const Derived&>(*this); }
};

}  // namespace vw::pairing
