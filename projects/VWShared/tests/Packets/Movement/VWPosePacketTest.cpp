#include <VWShared/Avatar/PoseWire.hpp>
#include <VWShared/Packets/Movement/VWPosePacket.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <cstring>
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

/// Where in the bytes the parts are.
constexpr std::size_t kEyesAt = 8;
constexpr std::size_t kHeadAt = 14;
constexpr std::size_t kLeftWristAt = 22;
constexpr std::size_t kLeftTurnAt = 28;

ByteBuffer payload_of(const TrackedBody& body) {
    auto bytes = VWPosePacket{1, body}.to_frame();
    bytes.erase(bytes.begin());
    return bytes;
}

void put(ByteBuffer& bytes, std::size_t at, std::array<std::int16_t, 3> numbers) {
    std::memcpy(bytes.data() + at, numbers.data(), sizeof(numbers));
}

TEST(VWPosePacketTest, RejectsWhatNobodyCanDo) {
    const auto accepts = [](std::size_t at, std::array<std::int16_t, 3> numbers) {
        auto bytes = payload_of(someone());
        put(bytes, at, numbers);
        return VWPosePacket::parse(bytes).has_value();
    };
    EXPECT_TRUE(accepts(kEyesAt, {100, 1600, 200}));
    EXPECT_FALSE(accepts(kEyesAt, {0, 3000, 0}));
    EXPECT_FALSE(accepts(kEyesAt, {0, 100, 0}));
    EXPECT_FALSE(accepts(kEyesAt, {1000, 1600, 1000}));
    EXPECT_FALSE(accepts(kHeadAt, {0, 0, 0}));
    EXPECT_FALSE(accepts(kHeadAt, {30000, 30000, 30000}));
    // Into somebody's face from afar.
    EXPECT_FALSE(accepts(kLeftWristAt, {0, 1500, 4000}));
    EXPECT_FALSE(accepts(kLeftTurnAt, {100, 0, 0}));
}

TEST(VWPosePacketTest, BringsTheSenderBackIntoTheLimits) {
    auto body = someone();
    // On the floor, far from where they stood, with a hand that the cameras have wrong.
    body.eyes = {1.5F, 0.05F, 1.5F};
    body.left->wrist = {6.0F, 0.0F, 0.0F};
    const auto parsed = round_trip(body);
    ASSERT_TRUE(parsed);
    EXPECT_NEAR(parsed->body().eyes.x, parsed->body().eyes.z, 0.001F);
    EXPECT_GT(parsed->body().eyes.x, 0.8F);
    EXPECT_GT(parsed->body().left->wrist.x, 2.0F);
}

TEST(VWPosePacketTest, RejectsAThirdHand) {
    auto bytes = payload_of(someone());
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

TEST(VWPosePacketTest, ChangedBytesGiveEitherNothingOrAPerson) {
    std::mt19937 random{7};
    const auto good = payload_of(someone());
    auto accepted = 0;
    for (int i = 0; i < 20'000; ++i) {
        auto bytes = good;
        for (auto changes = 1 + random() % 3; changes > 0; --changes) {
            bytes[random() % bytes.size()] = static_cast<std::byte>(random());
        }
        const auto parsed = VWPosePacket::parse(bytes);
        if (!parsed) {
            continue;
        }
        ++accepted;
        const auto& body = parsed->body();
        const auto& head = body.head;
        EXPECT_NEAR(std::hypot(std::hypot(head.x, head.y), std::hypot(head.z, head.w)), 1.0F, 1e-4F);
        EXPECT_LE(std::abs(body.yaw), 3.1416F);
        EXPECT_LE(std::hypot(body.eyes.x, body.eyes.z), avatar::PoseWire::kMaxLeanMetres);
        for (const auto& hand : {body.left, body.right}) {
            if (hand) {
                const auto way = hand->wrist - body.eyes;
                EXPECT_LE(std::hypot(way.x, way.y, way.z), avatar::PoseWire::kMaxReachMetres);
            }
        }
    }
    EXPECT_GT(accepted, 2'000);
    EXPECT_LT(accepted, 20'000);
}

}  // namespace
}  // namespace vw::packets
