#include "PersonBytes.hpp"

#include <VWClientCore/Body/PictureLengths.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

constexpr std::uint16_t kWhole = 65535;

/// A triangle of one by one metre that covers so much of its picture each way.
PersonBytes triangle(std::uint16_t across, std::uint16_t up) {
    PersonBytes bytes;
    bytes.points[1].place[0] = kWhole / 2;
    bytes.points[2].place[1] = kWhole / 2;
    bytes.points[1].uv[0] = across;
    bytes.points[2].uv[1] = up;
    return bytes;
}

TEST(PictureLengthsTest, APictureThatIsOnlyPartlyUsedIsLonger) {
    const auto whole = PersonFile::read(triangle(kWhole, kWhole).bytes()).value();
    const auto half = PersonFile::read(triangle(kWhole / 2, kWhole / 2).bytes()).value();
    EXPECT_NEAR(PictureLengths{whole}.of(0), 1.0F, 1e-3F);
    EXPECT_NEAR(PictureLengths{half}.of(0), 2.0F, 1e-3F);
}

TEST(PictureLengthsTest, WithoutAnyAreaItIsOneMetre) {
    const auto flat = PersonFile::read(triangle(0, 0).bytes()).value();
    EXPECT_EQ(PictureLengths{flat}.of(0), 1.0F);
}

}  // namespace
}  // namespace vw::client
