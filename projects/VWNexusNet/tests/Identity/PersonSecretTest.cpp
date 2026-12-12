#include <VWNexusNet/Identity/PersonSecret.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cctype>

namespace vw::nexus {
namespace {

constexpr PersonSecret::Bytes kBytes{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 255};

TEST(PersonSecretTest, GivesTheSameKeyPairEveryTime) {
    const PersonSecret secret{kBytes};
    EXPECT_EQ(secret.key_pair().public_key(), PersonSecret{kBytes}.key_pair().public_key());
    EXPECT_NE(secret.key_pair().public_key(), PersonSecret::random().key_pair().public_key());
}

/// People have this on paper, so it must never change.
TEST(PersonSecretTest, KeepsItsKeyAndCodeInEveryVersion) {
    const PersonSecret secret{kBytes};
    EXPECT_EQ(secret.code(), "000G-40R4-0M30-E209-185G-R38E-ZWVQ");
    EXPECT_EQ(secret.key_pair().pubkey_string(),
              "ed25519:AKs3Y8C7FFwokSDFofQ0DSxaDz72cGJHYCMee137xR0");
}

TEST(PersonSecretTest, IsReadFromItsCodeHoweverItIsTyped) {
    for (int round = 0; round < 200; ++round) {
        const auto secret = PersonSecret::random();
        auto code = secret.code();
        EXPECT_EQ(PersonSecret::from_code(code), secret);
        std::ranges::transform(code, code.begin(),
                               [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        std::ranges::replace(code, '-', ' ');
        std::ranges::replace(code, '0', 'o');
        std::ranges::replace(code, '1', 'l');
        EXPECT_EQ(PersonSecret::from_code(code), secret);
    }
}

TEST(PersonSecretTest, FindsMistakesInACode) {
    const auto code = PersonSecret{kBytes}.code();
    int accepted = 0;
    int tried = 0;
    for (std::size_t place = 0; place < code.size(); ++place) {
        for (const char wrong : std::string_view{"0123456789ABCDEFGHJKMNPQRSTVWXYZ"}) {
            auto typed = code;
            if (typed[place] != '-' && typed[place] != wrong) {
                typed[place] = wrong;
                accepted += PersonSecret::from_code(typed).has_value() ? 1 : 0;
                ++tried;
            }
        }
    }
    EXPECT_EQ(tried, 28 * 31);
    EXPECT_LE(accepted, 5);  // One in 1024 slips through.
    EXPECT_FALSE(PersonSecret::from_code(""));
    EXPECT_FALSE(PersonSecret::from_code(code + "0"));
    EXPECT_FALSE(PersonSecret::from_code(code.substr(1)));
    EXPECT_FALSE(PersonSecret::from_code("U" + code.substr(1)));
    EXPECT_FALSE(PersonSecret::from_code(std::string(100'000, 'A')));
}

}  // namespace
}  // namespace vw::nexus
