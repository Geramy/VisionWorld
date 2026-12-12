#include <VWNexusNet/Identity/PersonSecret.hpp>

#include <sodium.h>

#include <algorithm>

namespace vw::nexus {
namespace {

// Crockford's: without I, L, O and U, which are easily misread.
constexpr std::string_view kLetters = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
constexpr std::size_t kBitsPerLetter = 5;
/// 128 bits of the secret, 2 that are 0, and 10 that find a mistake.
constexpr std::size_t kSecretLetters = 26;
constexpr std::size_t kCodeLetters = kSecretLetters + 2;
constexpr std::size_t kGroup = 4;

/// Part of every key and code: changing one of these makes everyone a stranger.
constexpr std::string_view kKeyPurpose = "vision-world/person-key/v1";
constexpr std::string_view kCheckPurpose = "vision-world/person-code/v1";

using Hash = std::array<std::uint8_t, crypto_generichash_BYTES>;
static_assert(std::tuple_size_v<Hash> == lnsdk::kEd25519SeedSize);

Hash hash_for(std::string_view purpose, const PersonSecret::Bytes& secret) {
    Hash hash;
    crypto_generichash_state state;
    crypto_generichash_init(&state, nullptr, 0, hash.size());
    crypto_generichash_update(&state, reinterpret_cast<const std::uint8_t*>(purpose.data()),
                              purpose.size());
    crypto_generichash_update(&state, secret.data(), secret.size());
    crypto_generichash_final(&state, hash.data(), hash.size());
    sodium_memzero(&state, sizeof(state));
    return hash;
}

char letter(std::size_t value) {
    return kLetters[value % kLetters.size()];
}

std::string letters_of(const PersonSecret::Bytes& secret) {
    std::string letters;
    for (std::size_t index = 0; index < kSecretLetters; ++index) {
        std::size_t value = 0;
        for (std::size_t bit = index * kBitsPerLetter; bit < (index + 1) * kBitsPerLetter; ++bit) {
            const auto is_set =
                bit / 8 < secret.size() && (secret[bit / 8] >> (7 - bit % 8) & 1) != 0;
            value = value * 2 + (is_set ? 1 : 0);
        }
        letters += letter(value);
    }
    const auto check = hash_for(kCheckPurpose, secret);
    return letters + letter(check[0]) + letter(check[1]);
}

/// The value of a typed letter, or nothing for anything else.
std::optional<std::size_t> value_of(char typed) {
    auto upper = typed >= 'a' && typed <= 'z' ? static_cast<char>(typed - 'a' + 'A') : typed;
    upper = upper == 'O' ? '0' : upper == 'I' || upper == 'L' ? '1' : upper;
    const auto value = kLetters.find(upper);
    return value == std::string_view::npos ? std::nullopt : std::optional{value};
}

}  // namespace

PersonSecret PersonSecret::random() {
    Bytes bytes;
    randombytes_buf(bytes.data(), bytes.size());
    return PersonSecret{bytes};
}

PersonSecret::~PersonSecret() {
    sodium_memzero(bytes_.data(), bytes_.size());
}

std::optional<PersonSecret> PersonSecret::from_code(std::string_view typed) {
    std::string letters;
    Bytes bytes{};
    for (const auto character : typed) {
        if (character == ' ' || character == '-' || character == '\n') {
            continue;
        }
        const auto value = value_of(character);
        if (!value || letters.size() == kCodeLetters) {
            return std::nullopt;
        }
        for (std::size_t place = 0; place < kBitsPerLetter; ++place) {
            const auto bit = letters.size() * kBitsPerLetter + place;
            if (bit / 8 < bytes.size() && (*value >> (kBitsPerLetter - 1 - place) & 1) != 0) {
                bytes[bit / 8] |= static_cast<std::uint8_t>(0x80U >> bit % 8);
            }
        }
        letters += letter(*value);
    }
    if (letters != letters_of(bytes)) {
        return std::nullopt;
    }
    return PersonSecret{bytes};
}

std::string PersonSecret::code() const {
    auto code = letters_of(bytes_);
    for (auto place = kCodeLetters - kGroup; place > 0; place -= kGroup) {
        code.insert(place, 1, '-');
    }
    return code;
}

lnsdk::Identity PersonSecret::key_pair() const {
    auto seed = hash_for(kKeyPurpose, bytes_);
    lnsdk::Identity identity;
    identity.from_seed(seed);
    sodium_memzero(seed.data(), seed.size());
    return identity;
}

}  // namespace vw::nexus
