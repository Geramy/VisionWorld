#pragma once

#include <VWPairing/Crypto/ICrypto.hpp>

namespace vw::pairing {

/// Apple's CryptoKit.
class SystemCrypto : public ICrypto<SystemCrypto> {
private:
    friend ICrypto<SystemCrypto>;

    [[nodiscard]] Bytes32 do_random() const;
    [[nodiscard]] KeyPair do_make_keys() const;
    [[nodiscard]] std::optional<Bytes32> do_agree(const Bytes32& secret, const Bytes32& open) const;
    [[nodiscard]] Bytes32 do_sha256(View data) const;
    [[nodiscard]] Bytes32 do_hmac(View key, View data) const;
    [[nodiscard]] bool do_is_hmac(View key, View data, const Bytes32& expected) const;
    [[nodiscard]] Bytes do_seal(const Bytes32& key, std::uint64_t number, View also, View text) const;
    [[nodiscard]] std::optional<Bytes> do_open(const Bytes32& key, std::uint64_t number, View also,
                                               View sealed) const;
};

}  // namespace vw::pairing
