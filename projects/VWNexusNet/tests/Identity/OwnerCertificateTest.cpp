#include <VWNexusNet/Identity/OwnerCertificate.hpp>

#include <gtest/gtest.h>
#include <openssl/evp.h>
#include <openssl/x509.h>

#include <initializer_list>
#include <memory>
#include <ranges>
#include <string>
#include <utility>

namespace vw::nexus {
namespace {

using namespace std::chrono_literals;
using Purpose = OwnerCertificate::Purpose;

class OwnerCertificateTest : public ::testing::Test {
protected:
    static lnsdk::Identity somebody() {
        lnsdk::Identity identity;
        identity.generate();
        return identity;
    }
    static PublicKey key_of(const lnsdk::Identity& identity) {
        return PublicKey{identity.public_key()};
    }

    [[nodiscard]] std::string certificate(Purpose purpose = Purpose::Desk) const {
        return OwnerCertificate::make(owner_, key_of(holder_), purpose, now_);
    }
    /// Whose certificate of a desk `der` is.
    [[nodiscard]] std::optional<PublicKey> desk_of(const std::string& der) const {
        return OwnerCertificate::holder_of(der, key_of(owner_), Purpose::Desk, now_);
    }

    const OwnerCertificate::TimePoint now_ = std::chrono::system_clock::now();
    const lnsdk::Identity owner_ = somebody();
    const lnsdk::Identity holder_ = somebody();
};

TEST_F(OwnerCertificateTest, IsGoodForItsOwnerOnly) {
    EXPECT_EQ(desk_of(certificate()), key_of(holder_));
    for (const auto& other : {key_of(holder_), key_of(somebody())}) {
        EXPECT_FALSE(OwnerCertificate::holder_of(certificate(), other, Purpose::Desk, now_));
    }
}

TEST_F(OwnerCertificateTest, IsGoodForItsPurposeOnly) {
    for (const auto made : {Purpose::Desk, Purpose::World}) {
        for (const auto asked : {Purpose::Desk, Purpose::World}) {
            EXPECT_EQ(OwnerCertificate::holder_of(certificate(made), key_of(owner_), asked, now_)
                          .has_value(),
                      made == asked);
        }
    }
}

TEST_F(OwnerCertificateTest, AWrongClockLocksNobodyOut) {
    for (const auto purpose : {Purpose::Desk, Purpose::World}) {
        const auto is_good_at = [&, der = certificate(purpose)](std::chrono::hours wrong) {
            return OwnerCertificate::holder_of(der, key_of(owner_), purpose, now_ + wrong)
                .has_value();
        };
        const std::chrono::hours time = OwnerCertificate::time_for(purpose);
        for (const auto wrong : {-23h, -1h, 0h, 1h, 23h, time - 25h}) {
            EXPECT_TRUE(is_good_at(wrong)) << wrong.count();
        }
        EXPECT_FALSE(is_good_at(-25h));
        EXPECT_FALSE(is_good_at(time + 1h));
    }
}

TEST_F(OwnerCertificateTest, EveryChangedByteIsNoticed) {
    for (const auto good = certificate(); auto at : std::views::iota(0U, good.size())) {
        auto changed = good;
        changed[at] = static_cast<char>(changed[at] ^ 1);
        EXPECT_FALSE(desk_of(changed)) << at;
    }
    EXPECT_FALSE(desk_of(""));
    EXPECT_FALSE(desk_of(certificate().substr(1)));
    EXPECT_FALSE(desk_of(certificate() + "x"));
    EXPECT_FALSE(desk_of(std::string(OwnerCertificate::kMaxBytes + 1, 'x')));
}

TEST_F(OwnerCertificateTest, IsGoodFromAKeeperWhomTheOwnerLetSign) {
    const auto keeper = somebody();
    const auto make = [this](const lnsdk::Identity& by, const lnsdk::Identity& to, Purpose purpose,
                             std::chrono::hours ago = 0h) {
        return OwnerCertificate::make(by, key_of(to), purpose, now_ - ago);
    };
    const auto licence = make(owner_, keeper, Purpose::Keeper);
    const auto desk = make(keeper, holder_, Purpose::Desk);
    EXPECT_LE(desk.size() + licence.size(), OwnerCertificate::kMaxBytes);
    EXPECT_EQ(desk_of(desk + licence), key_of(holder_));

    const auto stranger = somebody();
    const auto old = OwnerCertificate::time_for(Purpose::Keeper);
    for (const auto& [what, der] : std::initializer_list<std::pair<const char*, std::string>>{
             {"alone", desk},
             {"the wrong way round", licence + desk},
             {"the keeper as a desk", licence},
             {"another purpose", make(keeper, holder_, Purpose::World) + licence},
             {"another keeper", make(stranger, holder_, Purpose::Desk) + licence},
             {"a desk as a keeper", desk + make(owner_, keeper, Purpose::Desk)},
             {"a keeper that nobody let", desk + make(keeper, keeper, Purpose::Keeper)},
             {"a keeper from long ago", desk + make(owner_, keeper, Purpose::Keeper, old)},
             {"more behind it", desk + licence + licence}}) {
        EXPECT_FALSE(desk_of(der)) << what;
    }
    const auto second = make(keeper, stranger, Purpose::Keeper);
    EXPECT_FALSE(OwnerCertificate::holder_of(second + licence, key_of(owner_), Purpose::Keeper,
                                             now_))
        << "a keeper makes no other keeper";
}

/// What the owner signs for another purpose, here a plain certificate.
TEST_F(OwnerCertificateTest, HasToSayWhatItIsFor) {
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
    EXPECT_FALSE(OwnerCertificate::is_good(plain.get(), key_of(owner_), Purpose::Desk, now_));
}

}  // namespace
}  // namespace vw::nexus
