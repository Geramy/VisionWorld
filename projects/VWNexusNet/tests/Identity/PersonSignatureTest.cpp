#include <VWNexusNet/Identity/PersonSecret.hpp>
#include <VWNexusNet/Identity/PersonSignature.hpp>

#include <gtest/gtest.h>

namespace vw::nexus {
namespace {

class PersonSignatureTest : public ::testing::Test {
protected:
    lnsdk::Identity person_ = PersonSecret::random().key_pair();
    net::UdpTicket ticket_ = net::UdpTicket::random();
    DeviceKey device_{1, 2, 3};
    PersonProof proof_ = PersonSignature::make(person_, ticket_, device_);
};

TEST_F(PersonSignatureTest, ShowsWhoWearsTheHeadset) {
    EXPECT_EQ(proof_.person.bytes, person_.public_key());
    EXPECT_TRUE(PersonSignature::is_good(proof_, ticket_, device_));
}

TEST_F(PersonSignatureTest, IsWorthNothingOnAnotherConnection) {
    EXPECT_FALSE(PersonSignature::is_good(proof_, net::UdpTicket::random(), device_));
}

TEST_F(PersonSignatureTest, IsWorthNothingFromAnotherDevice) {
    EXPECT_FALSE(PersonSignature::is_good(proof_, ticket_, DeviceKey{1, 2, 4}));
}

TEST_F(PersonSignatureTest, CannotBeMadeForSomeoneElse) {
    proof_.person.bytes = PersonSecret::random().key_pair().public_key();
    EXPECT_FALSE(PersonSignature::is_good(proof_, ticket_, device_));
    EXPECT_FALSE(PersonSignature::is_good(PersonProof{}, ticket_, device_));
}

TEST_F(PersonSignatureTest, IsNotAClaimWithoutASignature) {
    // What the app sends to a server for tests, see SocketVisitor.
    PersonProof claim;
    claim.person.bytes = {'A', 'd', 'a'};
    EXPECT_FALSE(PersonSignature::is_good(claim, ticket_, device_));
}

TEST_F(PersonSignatureTest, BreaksWithAnyByteOfIt) {
    for (auto& byte : proof_.signature) {
        byte ^= 1;
        EXPECT_FALSE(PersonSignature::is_good(proof_, ticket_, device_));
        byte ^= 1;
    }
    EXPECT_TRUE(PersonSignature::is_good(proof_, ticket_, device_));
}

}  // namespace
}  // namespace vw::nexus
