#include <VWNexusNet/Identity/PublicKey.hpp>

#include <LemonadeNexus/Crypto/CryptoTypes.hpp>
#include <LemonadeNexusSDK/Identity.hpp>
#include <openssl/sha.h>

#include <algorithm>
#include <span>

namespace vw::nexus {

std::optional<PublicKey> PublicKey::parse(std::string_view text) {
    constexpr std::string_view kPrefix = "ed25519:";
    if (text.starts_with(kPrefix)) {
        text.remove_prefix(kPrefix.size());
    }
    Bytes bytes;
    const auto decoded = lnsdk::Identity::from_base64(text);
    if (decoded.size() != bytes.size()) {
        return std::nullopt;
    }
    std::ranges::copy(decoded, bytes.begin());
    return PublicKey{bytes};
}

std::string PublicKey::text() const {
    return lnsdk::Identity::to_base64(bytes_);
}

std::string PublicKey::fingerprint() const {
    constexpr std::size_t kShownBytes = 16;
    std::array<std::uint8_t, SHA256_DIGEST_LENGTH> hash;
    SHA256(bytes_.data(), bytes_.size(), hash.data());
    return ::nexus::crypto::to_hex(std::span{hash}.first(kShownBytes));
}

}  // namespace vw::nexus
