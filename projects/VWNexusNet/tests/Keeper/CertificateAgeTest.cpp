#include <VWNexusNet/Keeper/CertificateAge.hpp>

#include <gtest/gtest.h>

namespace vw::nexus {
namespace {

using namespace std::chrono_literals;

constexpr CertificateAge::Clock::time_point kStart{1'000h};

TEST(CertificateAgeTest, AsksEveryDayAndSoonerWhenItGotNone) {
    CertificateAge age{std::chrono::days{7}};
    EXPECT_TRUE(age.is_due(kStart));
    age.failed(kStart);
    EXPECT_FALSE(age.is_due(kStart + 1s));
    EXPECT_TRUE(age.is_due(kStart + 2s));
    age.renewed(kStart);
    EXPECT_FALSE(age.is_due(kStart + 23h));
    EXPECT_TRUE(age.is_due(kStart + 24h));
}

TEST(CertificateAgeTest, WarnsAfterAWeekAndThenOnceADay) {
    CertificateAge age{std::chrono::days{7}};
    EXPECT_TRUE(age.should_warn(kStart)) << "there is none yet";
    EXPECT_FALSE(age.should_warn(kStart + 2s));
    age.renewed(kStart);
    constexpr auto kWeek = kStart + 7 * 24h;
    EXPECT_FALSE(age.should_warn(kWeek - 1s));
    EXPECT_TRUE(age.should_warn(kWeek));
    EXPECT_FALSE(age.should_warn(kWeek + 1h));
    EXPECT_TRUE(age.should_warn(kWeek + 24h));
    age.renewed(kWeek + 25h);
    EXPECT_FALSE(age.should_warn(kWeek + 49h));
}

}  // namespace
}  // namespace vw::nexus
