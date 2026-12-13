#include <VWNexusNet/Identity/WorldBadge.hpp>
#include <VWNexusNet/Identity/WorldSignature.hpp>

#include <gtest/gtest.h>

namespace vw::nexus {
namespace {

using Purpose = OwnerCertificate::Purpose;

class WorldSignatureTest : public ::testing::Test {
protected:
    static lnsdk::Identity somebody() {
        lnsdk::Identity identity;
        identity.generate();
        return identity;
    }
    static PublicKey key_of(const lnsdk::Identity& identity) {
        return PublicKey{identity.public_key()};
    }
    [[nodiscard]] std::string certificate(Purpose purpose = Purpose::World) const {
        return OwnerCertificate::make(owner_, key_of(server_), purpose, now_);
    }
    [[nodiscard]] std::optional<PublicKey> server_of(const WorldProof& proof) const {
        return WorldSignature::server_of(proof, key_of(owner_), question_, device_, now_);
    }

    const OwnerCertificate::TimePoint now_ = std::chrono::system_clock::now();
    const lnsdk::Identity owner_ = somebody();
    const lnsdk::Identity server_ = somebody();
    const WorldQuestion question_{1, 2, 3};
    const DeviceKey device_{4, 5, 6};
    const WorldBadge badge_{server_, certificate()};
    const WorldProof proof_ = badge_.show(question_, device_);
};

TEST_F(WorldSignatureTest, NamesTheServer) {
    EXPECT_EQ(server_of(proof_), key_of(server_));
}

TEST_F(WorldSignatureTest, IsGoodOnlyOnceAndForOneDevice) {
    EXPECT_FALSE(server_of(badge_.show(WorldQuestion{1, 2, 4}, device_)));
    EXPECT_FALSE(server_of(badge_.show(question_, DeviceKey{4, 5, 7})));
}

TEST_F(WorldSignatureTest, NeedsTheKeyOfTheCertificate) {
    EXPECT_FALSE(server_of(WorldSignature::make(somebody(), certificate(), question_, device_)));
    EXPECT_FALSE(server_of(WorldSignature::make(server_, certificate(Purpose::Desk), question_,
                                                device_)));
    EXPECT_FALSE(WorldSignature::server_of(proof_, key_of(somebody()), question_, device_, now_));
    EXPECT_FALSE(WorldSignature::server_of(proof_, key_of(owner_), question_, device_,
                                           now_ + OwnerCertificate::time_for(Purpose::World)));
}

TEST_F(WorldSignatureTest, BreaksWithAnyByteOfTheSignature) {
    auto changed = proof_;
    for (auto& byte : changed.signature) {
        byte ^= 1;
        EXPECT_FALSE(server_of(changed));
        byte ^= 1;
    }
    EXPECT_FALSE(server_of(WorldProof{}));
}

TEST_F(WorldSignatureTest, HoldsForOneProtocolOnly) {
    EXPECT_EQ(proof_.protocol, kProtocolVersion);
    auto changed = proof_;
    ++changed.protocol;
    EXPECT_FALSE(server_of(changed));
    EXPECT_TRUE(server_of(WorldSignature::make(server_, certificate(), question_, device_, 700)));
}

TEST_F(WorldSignatureTest, TheBadgeShowsTheNextCertificate) {
    WorldBadge badge{server_, {}};
    EXPECT_FALSE(server_of(badge.show(question_, device_)));
    badge.renew(certificate());
    EXPECT_TRUE(server_of(badge.show(question_, device_)));
}

}  // namespace
}  // namespace vw::nexus
