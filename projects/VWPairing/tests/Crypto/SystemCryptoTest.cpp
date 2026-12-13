#include "Hex.hpp"

#include <VWPairing/Crypto/KeyMaker.hpp>
#include <VWPairing/Crypto/SystemCrypto.hpp>

#include <gtest/gtest.h>

namespace vw::pairing {
namespace {

const SystemCrypto kCrypto;

/// RFC 5869, appendix A.1.
TEST(SystemCryptoTest, MakesKeysAsTheRfcShows) {
    const KeyMaker<SystemCrypto> keys{kCrypto};
    const auto key = keys.extract(from_hex("000102030405060708090a0b0c"), Bytes(22, 0x0b));
    EXPECT_EQ(key, key_from_hex("077709362c2e32df0ddc3f0dc47bba6390b6c73bb50f9c3122ec844ad7c2b3e5"));
    const auto made = keys.expand<2>(key, from_hex("f0f1f2f3f4f5f6f7f8f9"));
    EXPECT_EQ(made[0], key_from_hex("3cb25f25faacd57a90434f64d0362f2a2d2d0a90cf1a5a4c5db02d56ecc4c5bf"));
    EXPECT_EQ(Bytes(made[1].begin(), made[1].begin() + 10), from_hex("34007208d5b887185865"));
}

/// RFC 7748, section 6.1.
TEST(SystemCryptoTest, AgreesAsTheRfcShows) {
    EXPECT_EQ(kCrypto.agree(key_from_hex("77076d0a7318a57d3c16c17251b26645df4c2f87ebc0992ab177fba51db92c2a"),
                            key_from_hex("de9edb7d7b7dc1b4d35b61c2ece435373f8343c85b78674dadfc7e146f882b4f")),
              key_from_hex("4a5d9d5ba4ce2de1728e3bf480350f25e07e21c947d19e3376f09b3c1e161742"));
}

TEST(SystemCryptoTest, RefusesAKeyThatGivesEverybodyTheSame) {
    EXPECT_FALSE(kCrypto.agree(kCrypto.make_keys().secret, Bytes32{}));
    auto one = Bytes32{};
    one[0] = 1;
    EXPECT_FALSE(kCrypto.agree(kCrypto.make_keys().secret, one));
}

TEST(SystemCryptoTest, OpensOnlyWhatNobodyChanged) {
    const auto key = kCrypto.random();
    const auto sealed = kCrypto.seal(key, 7, view_of("also"), view_of("text"));
    EXPECT_EQ(sealed.size(), 4U + 16U);
    EXPECT_EQ(kCrypto.open(key, 7, view_of("also"), sealed), join(view_of("text")));
    EXPECT_FALSE(kCrypto.open(key, 8, view_of("also"), sealed));
    EXPECT_FALSE(kCrypto.open(key, 7, view_of("else"), sealed));
    auto changed = sealed;
    changed[0] ^= 1;
    EXPECT_FALSE(kCrypto.open(key, 7, view_of("also"), changed));
    EXPECT_FALSE(kCrypto.open(key, 7, view_of("also"), Bytes(15)));
}

}  // namespace
}  // namespace vw::pairing
