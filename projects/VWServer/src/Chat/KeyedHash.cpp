#include <VWServer/Chat/KeyedHash.hpp>

#include <stdlib.h>

#include <algorithm>
#include <bit>
#include <cstddef>

namespace vw::server {
namespace {

struct State {
    void mix(int rounds) {
        for (int i = 0; i < rounds; ++i) {
            a += b;
            b = std::rotl(b, 13) ^ a;
            a = std::rotl(a, 32);
            c += d;
            d = std::rotl(d, 16) ^ c;
            a += d;
            d = std::rotl(d, 21) ^ a;
            c += b;
            b = std::rotl(b, 17) ^ c;
            c = std::rotl(c, 32);
        }
    }
    void take(std::uint64_t word) {
        d ^= word;
        mix(2);
        a ^= word;
    }
    [[nodiscard]] std::uint64_t sum() const { return a ^ b ^ c ^ d; }

    std::uint64_t a;
    std::uint64_t b;
    std::uint64_t c;
    std::uint64_t d;
};

/// Up to 8 bytes, the first lowest.
std::uint64_t word_of(ByteView bytes) {
    std::uint64_t word = 0;
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        word |= std::to_integer<std::uint64_t>(bytes[i]) << (8U * i);
    }
    return word;
}

}  // namespace

KeyedHash::Key KeyedHash::Key::random() {
    Key key;
    arc4random_buf(&key, sizeof(key));
    return key;
}

chat::Seal KeyedHash::of(ByteView bytes, const Key& key) {
    constexpr std::size_t kWord = 8;
    State state{key.low ^ 0x736F'6D65'7073'6575ULL, key.high ^ 0x646F'7261'6E64'6F6DULL ^ 0xEEU,
                key.low ^ 0x6C79'6765'6E65'7261ULL, key.high ^ 0x7465'6462'7974'6573ULL};
    const auto length = static_cast<std::uint64_t>(bytes.size());
    for (; bytes.size() >= kWord; bytes = bytes.subspan(kWord)) {
        state.take(word_of(bytes.first(kWord)));
    }
    state.take(word_of(bytes) | length << 56U);
    state.c ^= 0xEEU;
    state.mix(4);
    const auto low = state.sum();
    state.b ^= 0xDDU;
    state.mix(4);
    return {.high = state.sum(), .low = low};
}

}  // namespace vw::server
