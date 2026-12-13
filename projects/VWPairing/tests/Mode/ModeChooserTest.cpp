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
    EXPECT_EQ(chooser_.offer(), PhoneOffer::None);
}

TEST_F(ModeChooserTest, PlaysWhenThereAreNoGlasses) {
    look_until_decided();
    EXPECT_EQ(chooser_.mode(), PhoneMode::Player);
    EXPECT_EQ(chooser_.offer(), PhoneOffer::None);
}

TEST_F(ModeChooserTest, OffersToPairAndPlaysMeanwhile) {
    see(Glasses::Unpaired, 0.2);
    look_until_decided();
    EXPECT_EQ(chooser_.mode(), PhoneMode::Player);
    EXPECT_EQ(chooser_.offer(), PhoneOffer::PairGlasses);
    chooser_.accept();
    EXPECT_EQ(chooser_.mode(), PhoneMode::Player) << "only pairing itself changes anything";
}

TEST_F(ModeChooserTest, AsksBeforeItMovesToTheGlasses) {
    look_until_decided();
    see(Glasses::Own);
    EXPECT_EQ(chooser_.mode(), PhoneMode::Player);
    ASSERT_EQ(chooser_.offer(), PhoneOffer::ContinueOnGlasses);
    chooser_.accept();
    EXPECT_EQ(chooser_.mode(), PhoneMode::Companion);
    EXPECT_EQ(chooser_.offer(), PhoneOffer::None);
}

TEST_F(ModeChooserTest, AsksBeforeItMovesBackToThePhone) {
    see(Glasses::Own);
    see(Glasses::None);
    wait(kLongGap);
    EXPECT_EQ(chooser_.mode(), PhoneMode::Companion);
    ASSERT_EQ(chooser_.offer(), PhoneOffer::ContinueOnPhone);
    chooser_.accept();
    EXPECT_EQ(chooser_.mode(), PhoneMode::Player);
}

TEST_F(ModeChooserTest, TakesTheOfferBackWhenTheGlassesReturn) {
    see(Glasses::Own);
    see(Glasses::None);
    wait(kLongGap);
    see(Glasses::Own);
    EXPECT_EQ(chooser_.mode(), PhoneMode::Companion);
    EXPECT_EQ(chooser_.offer(), PhoneOffer::None);
}

TEST_F(ModeChooserTest, SaysNothingAboutAShortGap) {
    see(Glasses::Own);
    see(Glasses::None);
    wait(5.0);
    EXPECT_EQ(chooser_.offer(), PhoneOffer::None);
    see(Glasses::Own);
    EXPECT_EQ(chooser_.mode(), PhoneMode::Companion);
}

TEST_F(ModeChooserTest, AsksOnceUntilTheGlassesWereGone) {
    look_until_decided();
    see(Glasses::Own);
    chooser_.decline();
    EXPECT_EQ(chooser_.offer(), PhoneOffer::None);
    wait(60.0);
    EXPECT_EQ(chooser_.offer(), PhoneOffer::None);
    see(Glasses::None);
    wait(kLongGap);
    see(Glasses::Own);
    EXPECT_EQ(chooser_.offer(), PhoneOffer::ContinueOnGlasses);
}

TEST_F(ModeChooserTest, AChoiceByHandHoldsWhateverIsSeen) {
    chooser_.choose(PhoneMode::Player);
    see(Glasses::Own);
    EXPECT_EQ(chooser_.mode(), PhoneMode::Player);
    EXPECT_EQ(chooser_.offer(), PhoneOffer::None);
    chooser_.choose(PhoneMode::Companion);
    see(Glasses::None);
    wait(kLongGap);
    EXPECT_EQ(chooser_.mode(), PhoneMode::Companion);
    EXPECT_EQ(chooser_.offer(), PhoneOffer::None);
}

TEST_F(ModeChooserTest, PlaysAtOnceWhenItMayNotLook) {
    chooser_.permit(NetworkPermission::Refused);
    EXPECT_EQ(chooser_.mode(), PhoneMode::Player);
    EXPECT_TRUE(chooser_.explains_permission());
    chooser_.permit(NetworkPermission::Granted);
    EXPECT_FALSE(chooser_.explains_permission());
}

TEST_F(ModeChooserTest, RefusingLaterDoesNotThrowACompanionIntoTheWorld) {
    see(Glasses::Own);
    chooser_.permit(NetworkPermission::Refused);
    EXPECT_EQ(chooser_.mode(), PhoneMode::Companion);
}

}  // namespace
}  // namespace vw::pairing
