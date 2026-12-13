#include <VWShared/Packets/Objects/VWLooseGripPacket.hpp>
#include <VWShared/Packets/Objects/VWLooseHandsPacket.hpp>
#include <VWShared/Packets/Objects/VWLooseMovesPacket.hpp>
#include <VWShared/Packets/Objects/VWLooseNewsPacket.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <random>

namespace vw::packets {
namespace {

const globe::Place kPlace = globe::Place::above(globe::Vector{0.36, 0.48, 0.8}, 20.0);

wire::LooseHand hand_with(float speed, std::uint32_t thing = 7, std::uint8_t hand = 1) {
    return {kPlace.x, kPlace.y, kPlace.z, 3,    thing, 0.0F, 0.6F, 0.0F,
            0.8F,     speed,    1.0F,     2.0F, 0.1F,  0.2F, 0.3F, hand};
}

wire::LooseThing thing_with(float spin) {
    return {kPlace.x, kPlace.y, kPlace.z, 0.0F, 0.6F, 0.0F, 0.8F, 1.0F,
            2.0F,     3.0F,     spin,     5.0F, 6.0F, 7,    1,    1, 0};
}

template <typename Packet>
ByteBuffer payload_of(const Packet& packet) {
    auto bytes = packet.to_frame();
    bytes.erase(bytes.begin());
    return bytes;
}

template <typename Packet>
void expect_only_the_right_length(const Packet& packet) {
    auto bytes = payload_of(packet);
    const auto right = bytes.size();
    bytes.push_back(std::byte{0});
    for (std::size_t size = 0; size <= bytes.size(); ++size) {
        EXPECT_EQ(Packet::parse(ByteView{bytes}.first(size)).has_value(), size == right) << size;
    }
}

TEST(VWLoosePacketsTest, AGripArrives) {
    const auto parsed = VWLooseGripPacket::parse(payload_of(VWLooseGripPacket{hand_with(4.0F), true}));
    ASSERT_TRUE(parsed);
    EXPECT_TRUE(parsed->is_taking());
    EXPECT_EQ(parsed->hand().x(), kPlace.x);
    EXPECT_EQ(parsed->hand().count(), 3U);
    EXPECT_EQ(parsed->hand().speed_x(), 4.0F);
    expect_only_the_right_length(VWLooseGripPacket{hand_with(4.0F), false});
}

TEST(VWLoosePacketsTest, AHandThatCannotBeIsRefused) {
    const auto is_taken = [](const wire::LooseHand& hand) {
        return VWLooseHandsPacket::parse(payload_of(VWLooseHandsPacket{{hand}})).has_value();
    };
    EXPECT_TRUE(is_taken(hand_with(4.0F)));
    EXPECT_FALSE(is_taken(hand_with(std::numeric_limits<float>::quiet_NaN())));
    EXPECT_FALSE(is_taken(hand_with(std::numeric_limits<float>::infinity())));
    EXPECT_FALSE(is_taken(hand_with(1000.0F)));
    EXPECT_FALSE(is_taken(hand_with(4.0F, 0)));
    EXPECT_FALSE(is_taken(hand_with(4.0F, 7, 2)));
    EXPECT_FALSE(is_taken(wire::LooseHand{}));
}

TEST(VWLoosePacketsTest, OneHandOrTwoButNotThree) {
    const auto hand = hand_with(1.0F);
    const auto two = payload_of(VWLooseHandsPacket{{hand, hand, hand}});
    ASSERT_TRUE(VWLooseHandsPacket::parse(two));
    EXPECT_EQ(VWLooseHandsPacket::parse(two)->hands().size(), 2U);
    auto three = two;
    three.insert(three.end(), two.begin(), two.begin() + sizeof(wire::LooseHand));
    EXPECT_FALSE(VWLooseHandsPacket::parse(three));
    EXPECT_FALSE(VWLooseHandsPacket::parse({}));
}

TEST(VWLoosePacketsTest, MovesArriveAndFitADatagram) {
    const wire::LooseMove move{7, 1, 10, -20, 30, 1, 2, 3, 4, 5, 6, 7, 8, 9, 3, 0};
    const VWLooseMovesPacket packet{99, kPlace, std::vector(100, move)};
    EXPECT_EQ(packet.moves().size(), VWLooseMovesPacket::kMaxMoves);
    EXPECT_LE(packet.to_frame().size(), kMaxUnreliableFrameBytes);
    const auto parsed = VWLooseMovesPacket::parse(payload_of(packet));
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->server_tick(), 99U);
    EXPECT_EQ(parsed->origin(), kPlace);
    ASSERT_EQ(parsed->moves().size(), VWLooseMovesPacket::kMaxMoves);
    EXPECT_EQ(parsed->moves().back().y(), -20);
    expect_only_the_right_length(VWLooseMovesPacket{99, kPlace, {move, move}});
}

TEST(VWLoosePacketsTest, NewsArrivesToTheLastBit) {
    const VWLooseNewsPacket packet{
        {.server_tick = 5, .things = {thing_with(4.0F)}, .holders = {{12, 7, 1}}, .gone = {8, 9}}};
    const auto parsed = VWLooseNewsPacket::parse(payload_of(packet));
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->news().server_tick, 5U);
    ASSERT_EQ(parsed->news().things.size(), 1U);
    EXPECT_EQ(parsed->news().things[0].z(), kPlace.z);
    EXPECT_EQ(parsed->news().things[0].spin_x(), 4.0F);
    ASSERT_EQ(parsed->news().holders.size(), 1U);
    EXPECT_EQ(parsed->news().holders[0].player(), 12U);
    EXPECT_EQ(parsed->news().gone, (std::vector<std::uint32_t>{8, 9}));
    EXPECT_FALSE(VWLooseNewsPacket::parse(payload_of(VWLooseNewsPacket{
        {.server_tick = 5, .things = {thing_with(NAN)}, .holders = {}, .gone = {}}})));
}

TEST(VWLoosePacketsTest, TheLargestNewsFits) {
    VWLooseNewsPacket::News news;
    news.things.assign(1000, thing_with(1.0F));
    news.holders.assign(1000, {12, 7, 1});
    news.gone.assign(10'000, 5);
    const VWLooseNewsPacket packet{std::move(news)};
    EXPECT_LE(packet.to_frame().size(), kMaxReliableFrameBytes);
    EXPECT_TRUE(VWLooseNewsPacket::parse(payload_of(packet)));
}

TEST(VWLoosePacketsTest, ChangedBytesDoNoHarm) {
    std::mt19937 random{3};
    const auto good = payload_of(VWLooseNewsPacket{
        {.server_tick = 5, .things = {thing_with(4.0F)}, .holders = {{12, 7, 1}}, .gone = {8}}});
    for (int i = 0; i < 20'000; ++i) {
        auto bytes = good;
        bytes[random() % bytes.size()] = static_cast<std::byte>(random());
        if (const auto parsed = VWLooseNewsPacket::parse(bytes)) {
            for (const auto& thing : parsed->news().things) {
                EXPECT_TRUE(std::isfinite(thing.speed_x()));
            }
        }
    }
}

}  // namespace
}  // namespace vw::packets
