#include <VWNexusNet/Identity/PublicKey.hpp>

#include <gtest/gtest.h>

namespace vw::nexus {
namespace {

TEST(PublicKeyTest, ReadsWhatItWrites) {
    const PublicKey key{{7, 8, 9}};
    EXPECT_EQ(PublicKey::parse(key.text()), key);
    EXPECT_EQ(PublicKey::parse("ed25519:" + key.text()), key);
}

TEST(PublicKeyTest, RefusesWhatIsNoKey) {
    for (const auto* text : {"", "ed25519:", "AAAA", "not a key", "ed25519:ed25519:"}) {
        EXPECT_FALSE(PublicKey::parse(text)) << text;
    }
}

TEST(PublicKeyTest, AFingerprintTellsKeysApartWithoutShowingThem) {
    const PublicKey key{{7}};
    EXPECT_EQ(key.fingerprint().size(), 32U);
    EXPECT_NE(key.fingerprint(), PublicKey{{8}}.fingerprint());
    EXPECT_EQ(key.fingerprint().find("0700"), std::string::npos);
}

}  // namespace
}  // namespace vw::nexus
