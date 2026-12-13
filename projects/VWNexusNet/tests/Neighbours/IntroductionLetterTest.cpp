#include <VWNexusNet/Neighbours/IntroductionLetter.hpp>
#include <VWShared/Neighbours/Acquaintance.hpp>
#include <VWShared/Neighbours/Neighbour.hpp>

#include <gtest/gtest.h>

namespace vw::nexus {
namespace {

using namespace std::chrono_literals;

class IntroductionLetterTest : public ::testing::Test {
protected:
    using Devices = std::vector<IntroductionLetter::Device>;

    static lnsdk::Identity somebody() {
        lnsdk::Identity identity;
        identity.generate();
        return identity;
    }
    static Devices some(std::size_t count) {
        Devices devices;
        for (std::size_t i = 0; i < count; ++i) {
            devices.push_back({PlayerId{i + 1},
                               {.mesh_pubkey = "key" + std::to_string(i),
                                .tunnel_ip = "10.65.0." + std::to_string(i + 2),
                                .endpoint = "203.0.113.9:4000",
                                .local_endpoints = {"192.168.1.4:4000"}}});
        }
        return devices;
    }
    [[nodiscard]] packets::VWIntroductionsPacket write(const Devices& devices) const {
        return IntroductionLetter::write(server_, own_, devices, now_ + 3min);
    }
    [[nodiscard]] std::optional<Devices> read(const packets::VWIntroductionsPacket& packet) const {
        return IntroductionLetter::read(packet, server_key_, own_, now_);
    }

    const lnsdk::Identity server_ = somebody();
    const PublicKey server_key_{server_.public_key()};
    const DeviceKey own_{1, 2, 3};
    const IntroductionLetter::WallTime now_ = std::chrono::system_clock::now();
};

TEST_F(IntroductionLetterTest, SaysWhoTheOthersAreAndUntilWhen) {
    const auto devices = read(write(some(2)));
    ASSERT_TRUE(devices);
    ASSERT_EQ(devices->size(), 2U);
    const auto& [player, peer] = devices->back();
    EXPECT_EQ(player, PlayerId{2});
    EXPECT_EQ(peer.mesh_pubkey, "key1");
    EXPECT_EQ(peer.tunnel_ip, "10.65.0.3");
    EXPECT_EQ(peer.endpoint, "203.0.113.9:4000");
    EXPECT_EQ(peer.local_endpoints, std::vector<std::string>{"192.168.1.4:4000"});
    const auto left = peer.ends_at - std::chrono::steady_clock::now();
    EXPECT_GT(left, 2min);
    EXPECT_LT(left, 4min);
    EXPECT_TRUE(read(write({}))) << "that ends all introductions";
}

TEST_F(IntroductionLetterTest, IsGoodOnlyFromThisServerForThisDeviceAndForAWhile) {
    const auto letter = write(some(1));
    const PublicKey other{somebody().public_key()};
    EXPECT_FALSE(IntroductionLetter::read(letter, other, own_, now_));
    EXPECT_FALSE(IntroductionLetter::read(letter, server_key_, DeviceKey{1, 2, 4}, now_));
    EXPECT_FALSE(IntroductionLetter::read(letter, server_key_, own_, now_ + 3min));
}

TEST_F(IntroductionLetterTest, NothingInItCanBeChanged) {
    const auto letter = write(some(1));
    for (std::size_t i = 0; i < letter.letter().size(); ++i) {
        auto changed = letter.letter();
        changed[i] ^= std::byte{1};
        EXPECT_FALSE(read({changed, letter.signature()})) << i;
    }
}

TEST_F(IntroductionLetterTest, NotEvenTheServerCanNameTooManyOrForTooLong) {
    EXPECT_TRUE(read(write(some(net::Neighbour::kMost))));
    EXPECT_FALSE(read(write(some(net::Neighbour::kMost + 1))));
    auto long_text = some(1);
    long_text.front().peer.endpoint = std::string(65, '1');
    EXPECT_FALSE(read(write(long_text)));

    using WallTime = IntroductionLetter::WallTime;
    for (const auto ends_at : {now_ + 24h, WallTime::max()}) {
        const auto forever = read(IntroductionLetter::write(server_, own_, some(1), ends_at));
        ASSERT_TRUE(forever);
        EXPECT_LE(forever->front().peer.ends_at,
                  std::chrono::steady_clock::now() + net::Acquaintance::kLasts);
        EXPECT_GT(forever->front().peer.ends_at, std::chrono::steady_clock::now());
    }
}

}  // namespace
}  // namespace vw::nexus
