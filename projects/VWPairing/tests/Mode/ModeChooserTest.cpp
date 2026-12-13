#include <VWPairing/Mode/ModeChooser.hpp>

#include <gtest/gtest.h>

namespace vw::pairing {
namespace {

constexpr double kLongGap = SteadySighting::kLongestGap + 1.0;

class ModeChooserTest : public testing::Test {
protected:
    void look_until_decided() {
        now_ += ModeChooser::kLookFor;
        chooser_.advance(now_);
    }
    void see(Glasses glasses, double later = 1.0) {
        now_ += later;
        chooser_.see(glasses, now_);
    }
    void wait(double seconds) {
        now_ += seconds;
        chooser_.advance(now_);
    }

    double now_ = 100.0;
    ModeChooser chooser_{now_};
};

TEST_F(ModeChooserTest, LooksFirst) {
    wait(ModeChooser::kLookFor - 0.1);
    EXPECT_EQ(chooser_.mode(), PhoneMode::Looking);
}

TEST_F(ModeChooserTest, OwnGlassesMakeItACompanionAtOnce) {
    see(Glasses::Own, 0.2);
    EXPECT_EQ(chooser_.mode(), PhoneMode::Companion);
}

TEST_F(ModeChooserTest, PlaysWhenThereAreNoGlasses) {
    look_until_decided();
    EXPECT_EQ(chooser_.mode(), PhoneMode::Player);
    EXPECT_FALSE(chooser_.offers_to_pair());
}

TEST_F(ModeChooserTest, FollowsTheGlassesAsTheyComeAndGo) {
    look_until_decided();
    see(Glasses::Own);
    EXPECT_EQ(chooser_.mode(), PhoneMode::Companion);
    see(Glasses::None);
    wait(kLongGap);
    EXPECT_EQ(chooser_.mode(), PhoneMode::Player);
    see(Glasses::Own);
    EXPECT_EQ(chooser_.mode(), PhoneMode::Companion);
}

TEST_F(ModeChooserTest, AShortGapChangesNothing) {
    see(Glasses::Own);
    see(Glasses::None);
    wait(5.0);
    EXPECT_EQ(chooser_.mode(), PhoneMode::Companion);
}

TEST_F(ModeChooserTest, OffersToPairAndPlaysMeanwhile) {
    see(Glasses::Unpaired, 0.2);
    look_until_decided();
    EXPECT_EQ(chooser_.mode(), PhoneMode::Player);
    EXPECT_TRUE(chooser_.offers_to_pair());
}

TEST_F(ModeChooserTest, OffersItOnceUntilTheGlassesWereGone) {
    see(Glasses::Unpaired);
    chooser_.decline();
    wait(60.0);
    EXPECT_FALSE(chooser_.offers_to_pair());
    see(Glasses::None);
    wait(kLongGap);
    see(Glasses::Unpaired);
    EXPECT_TRUE(chooser_.offers_to_pair());
}

TEST_F(ModeChooserTest, PairingMakesItACompanionBeforeTheGlassesConnect) {
    see(Glasses::Unpaired);
    chooser_.play();
    wait(60.0);
    chooser_.pair(now_);
    EXPECT_EQ(chooser_.mode(), PhoneMode::Companion) << "whatever they wanted before";
    see(Glasses::None);
    see(Glasses::Own, 5.0);
    EXPECT_EQ(chooser_.mode(), PhoneMode::Companion);
}

TEST_F(ModeChooserTest, GlassesThatNeverConnectAfterPairingDoNotHoldIt) {
    chooser_.pair(now_);
    see(Glasses::None);
    wait(kLongGap);
    EXPECT_EQ(chooser_.mode(), PhoneMode::Player);
}

TEST_F(ModeChooserTest, PlaysHereUntilTheGlassesComeAnew) {
    see(Glasses::Own);
    chooser_.play();
    wait(60.0);
    EXPECT_EQ(chooser_.mode(), PhoneMode::Player);
    see(Glasses::None);
    wait(kLongGap);
    see(Glasses::Own);
    EXPECT_EQ(chooser_.mode(), PhoneMode::Companion);
}

TEST_F(ModeChooserTest, NobodyIsTakenOutOfTheWorld) {
    chooser_.play();
    chooser_.hold(true, now_);
    see(Glasses::Own);
    wait(60.0);
    EXPECT_EQ(chooser_.mode(), PhoneMode::Player);
    chooser_.hold(false, now_);
    EXPECT_EQ(chooser_.mode(), PhoneMode::Companion) << "once they have left it themselves";
}

TEST_F(ModeChooserTest, PlaysAtOnceWhenItMayNotLook) {
    chooser_.permit(NetworkPermission::Refused);
    EXPECT_EQ(chooser_.mode(), PhoneMode::Player);
    EXPECT_TRUE(chooser_.explains_permission());
    chooser_.permit(NetworkPermission::Granted);
    EXPECT_FALSE(chooser_.explains_permission());
}

}  // namespace
}  // namespace vw::pairing
