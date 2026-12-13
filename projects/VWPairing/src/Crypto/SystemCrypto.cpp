#include <VWPairing/Crypto/SystemCrypto.hpp>

#include <VWPairing/Crypto/CryptoKitDoor.h>

#include <cstdlib>
#include <utility>

namespace vw::pairing {
namespace {

constexpr std::size_t kTagBytes = 16;

/// As Noise writes it: four zeros, then the number with its lowest byte first.
std::array<std::uint8_t, 12> nonce_of(std::uint64_t number) {
    std::array<std::uint8_t, 12> nonce{};
    for (std::size_t i = 0; i < sizeof(number); ++i) {
        nonce[4 + i] = static_cast<std::uint8_t>(number >> (8 * i));
    }
    return nonce;
}

}  // namespace

Bytes32 SystemCrypto::do_random() const {
    Bytes32 bytes;
    arc4random_buf(bytes.data(), bytes.size());
    return bytes;
}

KeyPair SystemCrypto::do_make_keys() const {
    KeyPair keys;
    vw_crypto_make_keys(keys.secret.data(), keys.open.data());
    return keys;
}

std::optional<Bytes32> SystemCrypto::do_agree(const Bytes32& secret, const Bytes32& open) const {
    Bytes32 shared;
    return vw_crypto_agree(secret.data(), open.data(), shared.data()) ? std::optional{shared} : std::nullopt;
}

Bytes32 SystemCrypto::do_sha256(View data) const {
    Bytes32 hash;
    vw_crypto_sha256(data.data(), data.size(), hash.data());
    return hash;
}

Bytes32 SystemCrypto::do_hmac(View key, View data) const {
    Bytes32 code;
    vw_crypto_hmac(key.data(), key.size(), data.data(), data.size(), code.data());
    return code;
}

bool SystemCrypto::do_is_hmac(View key, View data, const Bytes32& expected) const {
    return vw_crypto_is_hmac(key.data(), key.size(), data.data(), data.size(), expected.data());
}

Bytes SystemCrypto::do_seal(const Bytes32& key, std::uint64_t number, View also, View text) const {
    Bytes sealed(text.size() + kTagBytes);
    if (!vw_crypto_seal(key.data(), nonce_of(number).data(), also.data(), also.size(), text.data(),
                        text.size(), sealed.data())) {
        // Never send what is not sealed.
        std::abort();
    }
    return sealed;
}

std::optional<Bytes> SystemCrypto::do_open(const Bytes32& key, std::uint64_t number, View also,
                                           View sealed) const {
    if (sealed.size() < kTagBytes) {
        return std::nullopt;
    }
    Bytes text(sealed.size() - kTagBytes);
    // An empty vector has no address of its own.
    std::uint8_t nothing = 0;
    const bool is_right = vw_crypto_open(key.data(), nonce_of(number).data(), also.data(), also.size(),
                                         sealed.data(), sealed.size(), text.empty() ? &nothing : text.data());
    return is_right ? std::optional{std::move(text)} : std::nullopt;
}

}  // namespace vw::pairing
