#include <VWNexusNet/Desk/DeskCertificate.hpp>

#include <gtest/gtest.h>
#include <openssl/evp.h>
#include <openssl/x509.h>

#include <memory>

namespace vw::nexus {
namespace {

using namespace std::chrono_literals;

class DeskCertificateTest : public ::testing::Test {
protected:
    static lnsdk::Identity somebody() {
        lnsdk::Identity identity;
        identity.generate();
        return identity;
    }
    static PublicKey key_of(const lnsdk::Identity& identity) {
        return PublicKey{identity.public_key()};
    }

    const DeskCertificate::TimePoint now_ = std::chrono::system_clock::now();
    const lnsdk::Identity owner_ = somebody();
    const lnsdk::Identity desk_ = somebody();
    const std::string certificate_ = DeskCertificate::make(owner_, key_of(desk_), now_);
};

TEST_F(DeskCertificateTest, IsGoodForItsOwnerOnly) {
    EXPECT_TRUE(DeskCertificate::is_good(certificate_, key_of(owner_), now_));
    EXPECT_FALSE(DeskCertificate::is_good(certificate_, key_of(desk_), now_));
    EXPECT_FALSE(DeskCertificate::is_good(certificate_, key_of(somebody()), now_));
}

TEST_F(DeskCertificateTest, AWrongClockLocksNobodyOut) {
    const auto owner = key_of(owner_);
    for (const auto wrong : {-23h, -1h, 1h, 23h, 28 * 24h}) {
        EXPECT_TRUE(DeskCertificate::is_good(certificate_, owner, now_ + wrong)) << wrong.count();
    }
    EXPECT_FALSE(DeskCertificate::is_good(certificate_, owner, now_ - 25h));
    EXPECT_FALSE(DeskCertificate::is_good(certificate_, owner, now_ + 31 * 24h));
}

TEST_F(DeskCertificateTest, EveryChangedByteIsNoticed) {
    for (std::size_t at = 0; at < certificate_.size(); ++at) {
        auto changed = certificate_;
        changed[at] = static_cast<char>(changed[at] ^ 1);
        EXPECT_FALSE(DeskCertificate::is_good(changed, key_of(owner_), now_)) << at;
    }
    EXPECT_FALSE(DeskCertificate::is_good("", key_of(owner_), now_));
    EXPECT_FALSE(DeskCertificate::is_good(certificate_.substr(1), key_of(owner_), now_));
}

/// What the owner signs for another purpose, here a plain certificate.
TEST_F(DeskCertificateTest, ItHasToSayThatItIsForADesk) {
    const auto seed = owner_.seed();
    const std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)> key{
        EVP_PKEY_new_raw_private_key(EVP_PKEY_ED25519, nullptr, seed.data(), seed.size()),
        &EVP_PKEY_free};
    const std::unique_ptr<X509, decltype(&X509_free)> plain{X509_new(), &X509_free};
    X509_set_version(plain.get(), X509_VERSION_3);
    X509_gmtime_adj(X509_getm_notBefore(plain.get()), -60);
    X509_gmtime_adj(X509_getm_notAfter(plain.get()), 60);
    X509_NAME_add_entry_by_txt(X509_get_subject_name(plain.get()), "CN", MBSTRING_ASC,
                               reinterpret_cast<const unsigned char*>("Vision World desk"), -1, -1,
                               0);
    X509_set_pubkey(plain.get(), key.get());
    ASSERT_GT(X509_sign(plain.get(), key.get(), nullptr), 0);
    EXPECT_FALSE(DeskCertificate::is_good(plain.get(), key_of(owner_), now_));
}

}  // namespace
}  // namespace vw::nexus
