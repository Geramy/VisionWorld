#include <VWNexusNet/Desk/DeskSettings.hpp>

#include <gtest/gtest.h>

namespace vw::nexus {
namespace {

TEST(DeskSettingsTest, ReadsAnAddressAndAKey) {
    const auto key = PublicKey{{1, 2, 3}};
    const auto usual = DeskSettings::from("world.example", key.text());
    EXPECT_EQ(usual.host, "world.example");
    EXPECT_EQ(usual.port, DeskSettings::kUsualPort);
    EXPECT_EQ(usual.owner, key);
    EXPECT_EQ(DeskSettings::from("192.0.2.1:99", key.text()).port, 99);
}

TEST(DeskSettingsTest, RefusesWhatIsNoDesk) {
    const auto key = PublicKey{{1}}.text();
    EXPECT_THROW(static_cast<void>(DeskSettings::from("", key)), std::invalid_argument);
    EXPECT_THROW(static_cast<void>(DeskSettings::from("host:x", key)), std::invalid_argument);
    EXPECT_THROW(static_cast<void>(DeskSettings::from("host", "key")), std::invalid_argument);
}

}  // namespace
}  // namespace vw::nexus
