#include <VWShared/Packets/Session/VWHelloPacket.hpp>

#include <VWSchemas/session/Hello_generated.h>

#include <gtest/gtest.h>

#include <span>
#include <string>

namespace vw::packets {
namespace {

std::optional<VWHelloPacket> round_trip(const std::string& name) {
    const auto frame = VWHelloPacket{3, name}.to_frame();
    return VWHelloPacket::parse(ByteView{frame}.subspan(1));
}

TEST(VWHelloPacketTest, KeepsEveryValue) {
    const auto parsed = round_trip("Zoë");
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->protocol_version(), 3U);
    EXPECT_EQ(parsed->display_name(), "Zoë");
}

TEST(VWHelloPacketTest, NobodyArrivesWithARudeName) {
    const auto parsed = round_trip("Big Bitch");
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->display_name(), VWHelloPacket::kNobody);
}

TEST(VWHelloPacketTest, LimitsTheNameLength) {
    EXPECT_FALSE(round_trip(""));
    EXPECT_TRUE(round_trip(std::string(VWHelloPacket::kMaxNameBytes, 'a')));
    EXPECT_FALSE(round_trip(std::string(VWHelloPacket::kMaxNameBytes + 1, 'a')));
}

TEST(VWHelloPacketTest, RefusesAHelloWithoutAName) {
    flatbuffers::FlatBufferBuilder builder;
    const auto table = builder.StartTable();
    builder.AddElement<std::uint32_t>(wire::Hello::VT_PROTOCOL_VERSION, 3, 0);
    builder.Finish(flatbuffers::Offset<wire::Hello>{builder.EndTable(table)});
    EXPECT_FALSE(VWHelloPacket::parse(
        std::as_bytes(std::span{builder.GetBufferPointer(), builder.GetSize()})));
}

TEST(VWHelloPacketTest, SurvivesTruncatedAndCorruptedBytes) {
    const auto frame = VWHelloPacket{3, "Visitor"}.to_frame();
    const auto payload = ByteView{frame}.subspan(1);

    for (std::size_t size = 0; size < payload.size(); ++size) {
        static_cast<void>(VWHelloPacket::parse(payload.first(size)));
    }
    for (std::size_t i = 0; i < payload.size(); ++i) {
        for (int value = 0; value < 256; ++value) {
            ByteBuffer damaged{payload.begin(), payload.end()};
            damaged[i] = static_cast<std::byte>(value);
            if (const auto parsed = VWHelloPacket::parse(damaged)) {
                EXPECT_LE(parsed->display_name().size(), VWHelloPacket::kMaxNameBytes);
            }
        }
    }
    EXPECT_FALSE(VWHelloPacket::parse({}));
}

}  // namespace
}  // namespace vw::packets
