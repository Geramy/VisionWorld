#include <VWShared/Avatar/CoarsePoseWire.hpp>
#include <VWShared/Packets/Movement/VWPosesPacket.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <random>

namespace vw::packets {
namespace {

using avatar::CoarsePoseWire;
using avatar::TrackedBody;
using avatar::TrackedHand;

TrackedHand hand_at(const avatar::Vector3& wrist) {
    TrackedHand hand{.wrist = wrist, .turn = {0.5F, -0.5F, 0.5F, 0.5F}, .to_elbow = {0.1F, -0.2F, -0.05F}};
    // The index finger points, the others are a fist.
    for (std::size_t finger = 1; finger < 4; ++finger) {
        hand.fingers[finger * 4] = hand.fingers[finger * 4 + 2] = hand.fingers[finger * 4 + 3] = 1.2F;
    }
    return hand;
}

TrackedBody someone() {
    return {.yaw = 3.0F,
            .eyes = {-0.2F, 1.6F, 0.3F},
            .head = {0.0F, 0.6F, 0.0F, 0.8F},
            .left = hand_at({0.3F, 1.2F, 0.4F}),
            .right = hand_at({-0.3F, 2.1F, 0.2F})};
}

ByteBuffer payload_of(std::vector<wire::CoarsePose> poses) {
    auto bytes = VWPosesPacket{77, std::move(poses)}.to_frame();
    bytes.erase(bytes.begin());
    return bytes;
}

TEST(VWPosesPacketTest, KeepsWhatOthersSee) {
    const auto sent = someone();
    const auto parsed = VWPosesPacket::parse(payload_of({CoarsePoseWire::write(PlayerId{9}, 5, sent)}));
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->server_tick(), 77U);
    ASSERT_EQ(parsed->poses().size(), 1U);
    const auto& pose = parsed->poses().front();
    EXPECT_EQ(pose.player_id(), 9U);
    EXPECT_EQ(CoarsePoseWire::age_of(pose), 5U);
    const auto body = CoarsePoseWire::read(pose);
    ASSERT_TRUE(body && body->left && body->right);
    EXPECT_NEAR(body->yaw, sent.yaw, 0.001F);
    EXPECT_NEAR(body->head.y, sent.head.y, 0.006F);
    EXPECT_NEAR(body->eyes.x, sent.eyes.x, 0.006F);
    EXPECT_NEAR(body->eyes.y, sent.eyes.y, 0.006F);
    for (const auto& [a, b] : {std::pair{*body->left, *sent.left}, std::pair{*body->right, *sent.right}}) {
        EXPECT_NEAR(a.wrist.x, b.wrist.x, 0.007F);
        EXPECT_NEAR(a.wrist.y, b.wrist.y, 0.007F);
        EXPECT_NEAR(a.wrist.z, b.wrist.z, 0.007F);
        EXPECT_NEAR(a.turn.y, b.turn.y, 0.006F);
        EXPECT_NEAR(a.to_elbow.y, b.to_elbow.y, 0.003F);
        EXPECT_NEAR(a.fingers[0], 0.0F, 0.01F);
        EXPECT_NEAR(a.fingers[4 + 2], 1.2F, 0.01F);
    }
}

TEST(VWPosesPacketTest, IsSmall) {
    EXPECT_EQ(sizeof(wire::CoarsePose), 48U);
    EXPECT_GE(VWPosesPacket::kMaxPoses, 20U);
}

TEST(VWPosesPacketTest, OldNewsIsNoYoungerThanItSays) {
    EXPECT_EQ(CoarsePoseWire::age_of(CoarsePoseWire::write(PlayerId{1}, 500, {})), CoarsePoseWire::kMostAge);
}

TEST(VWPosesPacketTest, RejectsEveryWrongLength) {
    const auto pose = CoarsePoseWire::write(PlayerId{9}, 0, someone());
    auto bytes = payload_of({pose, pose});
    const auto right = bytes.size();
    bytes.push_back(std::byte{0});
    for (std::size_t size = 0; size <= bytes.size(); ++size) {
        EXPECT_EQ(VWPosesPacket::parse(ByteView{bytes}.first(size)).has_value(), size == right) << size;
    }
}

TEST(VWPosesPacketTest, ChangedBytesGiveEitherNothingOrPeople) {
    std::mt19937 random{11};
    const auto good = payload_of({CoarsePoseWire::write(PlayerId{9}, 0, someone())});
    auto accepted = 0;
    for (int i = 0; i < 20'000; ++i) {
        auto bytes = good;
        for (auto changes = 1 + random() % 3; changes > 0; --changes) {
            bytes[random() % bytes.size()] = static_cast<std::byte>(random());
        }
        const auto parsed = VWPosesPacket::parse(bytes);
        for (const auto& pose : parsed ? parsed->poses() : std::vector<wire::CoarsePose>{}) {
            ++accepted;
            const auto body = CoarsePoseWire::read(pose);
            ASSERT_TRUE(body);
            EXPECT_LT(std::hypot(body->eyes.x, body->eyes.z), 1.9F);
            EXPECT_LT(body->eyes.y, 2.6F);
        }
    }
    EXPECT_GT(accepted, 2'000);
}

}  // namespace
}  // namespace vw::packets
