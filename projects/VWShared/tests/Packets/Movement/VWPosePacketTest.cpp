#include <VWShared/Avatar/PoseWire.hpp>
#include <VWShared/Packets/Movement/VWPosePacket.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <random>

namespace vw::packets {
namespace {

using avatar::TrackedBody;
using avatar::TrackedHand;

TrackedHand hand_at(const avatar::Vector3& wrist) {
    TrackedHand hand{.wrist = wrist, .turn = {0.5F, -0.5F, 0.5F, 0.5F}, .to_elbow = {0.1F, -0.2F, -0.05F}};
    for (std::size_t i = 0; i < hand.fingers.size(); ++i) {
        hand.fingers[i] = 0.08F * static_cast<float>(i) - 0.4F;
    }
    return hand;
}

TrackedBody someone() {
    return {.yaw = -2.5F,
            .eyes = {0.1F, 1.6F, 0.2F},
            .head = {0.0F, 0.6F, 0.0F, 0.8F},
            .left = hand_at({0.3F, 1.2F, 0.4F}),
            .right = hand_at({-0.3F, 1.9F, 0.2F})};
}

std::optional<VWPosePacket> round_trip(const TrackedBody& body) {
    const auto frame = VWPosePacket{1234, body}.to_frame();
    return VWPosePacket::parse(ByteView{frame}.subspan(1));
}

void expect_near(const avatar::Vector3& a, const avatar::Vector3& b, float metres) {
    EXPECT_NEAR(a.x, b.x, metres);
    EXPECT_NEAR(a.y, b.y, metres);
    EXPECT_NEAR(a.z, b.z, metres);
}

TEST(VWPosePacketTest, KeepsEveryValueCloseEnough) {
    const auto sent = someone();
    const auto parsed = round_trip(sent);

    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->time_ms(), 1234U);
    const auto& body = parsed->body();
    EXPECT_NEAR(body.yaw, sent.yaw, 0.0002F);
    EXPECT_NEAR(body.head.y, sent.head.y, 0.0001F);
    expect_near(body.eyes, sent.eyes, 0.0006F);
    ASSERT_TRUE(body.left && body.right);
    expect_near(body.left->wrist, sent.left->wrist, 0.0006F);
    expect_near(body.right->wrist, sent.right->wrist, 0.0006F);
    expect_near(body.right->to_elbow, sent.right->to_elbow, 0.003F);
    EXPECT_NEAR(body.right->turn.y, sent.right->turn.y, 0.0001F);
    for (std::size_t i = 0; i < TrackedHand::kFingerAngles; ++i) {
        EXPECT_NEAR(body.left->fingers[i], sent.left->fingers[i], 0.009F) << i;
    }
}

TEST(VWPosePacketTest, IsSmall) {
    EXPECT_EQ(sizeof(wire::Pose), 104U);
}

TEST(VWPosePacketTest, HandsMayBeMissing) {
    auto body = someone();
    body.left.reset();
    const auto parsed = round_trip(body);
    ASSERT_TRUE(parsed);
    EXPECT_FALSE(parsed->body().left);
    EXPECT_TRUE(parsed->body().right);
}

TEST(VWPosePacketTest, RejectsEveryWrongLength) {
    ByteBuffer bytes = VWPosePacket{1, someone()}.to_frame();
    bytes.erase(bytes.begin());
    bytes.push_back(std::byte{0});
    for (std::size_t size = 0; size <= bytes.size(); ++size) {
        const bool accepted = VWPosePacket::parse(ByteView{bytes}.first(size)).has_value();
        EXPECT_EQ(accepted, size == sizeof(wire::Pose)) << size;
    }
}

TEST(VWPosePacketTest, RejectsWhatNobodyCanDo) {
    const auto with = [](auto change) {
        auto body = someone();
        change(body);
        return round_trip(body);
    };
    EXPECT_FALSE(with([](auto& body) { body.eyes = {0.0F, 3.0F, 0.0F}; }));
    EXPECT_FALSE(with([](auto& body) { body.eyes = {0.0F, 0.1F, 0.0F}; }));
    EXPECT_FALSE(with([](auto& body) { body.eyes = {1.0F, 1.6F, 1.0F}; }));
    EXPECT_FALSE(with([](auto& body) { body.head = {}, body.head.w = 0.0F; }));
    EXPECT_FALSE(with([](auto& body) { body.head = {1.0F, 1.0F, 1.0F, 1.0F}; }));
    // Into somebody's face from afar.
    EXPECT_FALSE(with([](auto& body) { body.left->wrist = {0.0F, 1.5F, 4.0F}; }));
    EXPECT_FALSE(with([](auto& body) { body.right->turn = {0.1F, 0.0F, 0.0F, 0.1F}; }));
}

TEST(VWPosePacketTest, RejectsAThirdHand) {
    auto bytes = VWPosePacket{1, someone()}.to_frame();
    bytes.erase(bytes.begin());
    constexpr std::size_t kHandsAt = 6;
    ASSERT_EQ(bytes[kHandsAt], std::byte{3});
    bytes[kHandsAt] = std::byte{7};
    EXPECT_FALSE(VWPosePacket::parse(bytes));
}

TEST(VWPosePacketTest, SendsNothingThatIsNotANumber) {
    auto body = someone();
    body.yaw = std::numeric_limits<float>::infinity();
    body.left->fingers[3] = std::numeric_limits<float>::quiet_NaN();
    body.left->to_elbow.x = 1e30F;
    const auto parsed = round_trip(body);
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->body().yaw, 0.0F);
    EXPECT_EQ(parsed->body().left->fingers[3], 0.0F);
    EXPECT_LT(parsed->body().left->to_elbow.x, 0.7F);
}

TEST(VWPosePacketTest, AnyBytesGiveEitherNothingOrAPerson) {
    std::mt19937 random{7};
    ByteBuffer bytes(sizeof(wire::Pose));
    for (int i = 0; i < 20'000; ++i) {
        std::ranges::generate(bytes, [&] { return static_cast<std::byte>(random()); });
        if (const auto parsed = VWPosePacket::parse(bytes)) {
            const auto& body = parsed->body();
            EXPECT_TRUE(std::isfinite(body.head.w) && std::abs(body.yaw) < 3.2F);
            EXPECT_LE(std::hypot(body.eyes.x, body.eyes.z), avatar::PoseWire::kMaxLeanMetres);
        }
    }
}

}  // namespace
}  // namespace vw::packets
