#include <VWClientCore/Look/Tone.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

TEST(ToneTest, GoesThereAndBack) {
    for (const std::uint32_t color : {0x00'00'00U, 0xFF'FF'FFU, 0xC0'88'62U, 0x01'0A'FEU}) {
        EXPECT_EQ(Tone::to_color(Tone::to_light(color)), color);
    }
}

TEST(ToneTest, HalfTheLightLooksBrighterThanHalf) {
    EXPECT_EQ(Tone::to_color({0.5F, 0.5F, 0.5F}), 0xBC'BC'BCU);
    EXPECT_EQ(Tone::to_color({9.0F, -1.0F, 0.0F}), 0xFF'00'00U);
}

}  // namespace
}  // namespace vw::client
