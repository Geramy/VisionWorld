#include <VWClientCore/Touch/WalkKeys.hpp>

#include <gtest/gtest.h>

#include <cmath>

namespace vw::client {
namespace {

TEST(WalkKeysTest, WalksWhileAKeyIsDown) {
    WalkKeys keys;
    keys.set(WalkKey::Forward, true);
    EXPECT_FLOAT_EQ(keys.read().forward, 1.0F);
    EXPECT_FLOAT_EQ(keys.read().run, 0.0F);
    keys.set(WalkKey::Run, true);
    EXPECT_FLOAT_EQ(keys.read().run, 1.0F);
    keys.set(WalkKey::Forward, false);
    EXPECT_FLOAT_EQ(keys.read().forward, 0.0F);
}

TEST(WalkKeysTest, IsNotFasterAcross) {
    WalkKeys keys;
    keys.set(WalkKey::Forward, true);
    keys.set(WalkKey::Right, true);
    const auto input = keys.read();
    EXPECT_NEAR(std::hypot(input.right, input.forward), 1.0F, 1e-6F);
}

TEST(WalkKeysTest, OppositeKeysStand) {
    WalkKeys keys;
    keys.set(WalkKey::Left, true);
    keys.set(WalkKey::Right, true);
    EXPECT_FLOAT_EQ(keys.read().right, 0.0F);
}

TEST(WalkKeysTest, NothingStaysDownAfterTheAppWasLeft) {
    WalkKeys keys;
    keys.set(WalkKey::Back, true);
    keys.release_all();
    EXPECT_FLOAT_EQ(keys.read().forward, 0.0F);
}

}  // namespace
}  // namespace vw::client
