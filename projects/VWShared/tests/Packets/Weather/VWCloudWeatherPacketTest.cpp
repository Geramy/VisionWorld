#include <VWShared/Packets/Weather/VWCloudWeatherPacket.hpp>

#include <gtest/gtest.h>

#include <limits>

namespace vw::packets {
namespace {

std::optional<VWCloudWeatherPacket> round_trip(const CloudWeather& weather) {
    const auto frame = VWCloudWeatherPacket{90, weather}.to_frame();
    return VWCloudWeatherPacket::parse(ByteView{frame}.subspan(1));
}

TEST(VWCloudWeatherPacketTest, KeepsEveryNumber) {
    const auto sent = CloudWeather::standard_at(1'796'000'000.25);
    const auto parsed = round_trip(sent);
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->server_tick(), 90U);
    const auto& received = parsed->weather();
    EXPECT_EQ(received.seed, sent.seed);
    EXPECT_EQ(received.cover, sent.cover);
    EXPECT_EQ(received.change, sent.change);
    EXPECT_EQ(received.change_per_second, sent.change_per_second);
    for (std::size_t layer = 0; layer < CloudWeather::kLayers; ++layer) {
        EXPECT_EQ(received.layers[layer].drift_x, sent.layers[layer].drift_x);
        EXPECT_EQ(received.layers[layer].drift_z, sent.layers[layer].drift_z);
        EXPECT_EQ(received.layers[layer].wind_x, sent.layers[layer].wind_x);
        EXPECT_EQ(received.layers[layer].wind_z, sent.layers[layer].wind_z);
    }
}

TEST(VWCloudWeatherPacketTest, RejectsOtherSizesAndImpossibleWeather) {
    const auto frame = VWCloudWeatherPacket{1, {}}.to_frame();
    EXPECT_FALSE(VWCloudWeatherPacket::parse(ByteView{frame}.subspan(1, frame.size() - 2)));
    CloudWeather storm;
    storm.layers[1].wind_x = std::numeric_limits<float>::quiet_NaN();
    EXPECT_FALSE(round_trip(storm));
    EXPECT_FALSE(round_trip({.cover = 2.0F}));
}

}  // namespace
}  // namespace vw::packets
