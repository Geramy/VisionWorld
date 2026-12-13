#include <VWVoice/Microphone/MicrophoneSwitch.hpp>

#include <gtest/gtest.h>

namespace vw::voice {
namespace {

using Moment = MicrophoneSwitch::Moment;
using Permission = MicrophoneSwitch::Permission;

constexpr Moment kGood{.is_in_world = true, .keeps_private = true,
                       .permission = Permission::Granted};

TEST(MicrophoneSwitchTest, IsOffUntilPressed) {
    MicrophoneSwitch microphone;
    microphone.follow(kGood);
    EXPECT_FALSE(microphone.is_on());
    EXPECT_FALSE(microphone.press(kGood));
    EXPECT_TRUE(microphone.is_on());
    EXPECT_FALSE(microphone.press(kGood));
    EXPECT_FALSE(microphone.is_on());
}

TEST(MicrophoneSwitchTest, AsksOnlyOnceThePlayerWantsToSpeak) {
    auto moment = kGood;
    moment.permission = Permission::NotAsked;
    MicrophoneSwitch microphone;
    microphone.follow(moment);
    EXPECT_FALSE(microphone.waits_for_permission());
    EXPECT_FALSE(microphone.press(moment));
    EXPECT_TRUE(microphone.waits_for_permission());
    EXPECT_FALSE(microphone.is_on());
    microphone.follow(kGood);
    EXPECT_TRUE(microphone.is_on());
    EXPECT_FALSE(microphone.waits_for_permission());
}

TEST(MicrophoneSwitchTest, ARefusalKeepsItOff) {
    auto moment = kGood;
    moment.permission = Permission::NotAsked;
    MicrophoneSwitch microphone;
    microphone.press(moment);
    moment.permission = Permission::Refused;
    microphone.follow(moment);
    EXPECT_FALSE(microphone.is_on());
    EXPECT_FALSE(microphone.waits_for_permission());
    EXPECT_TRUE(microphone.press(moment)) << "the player learns why";
    EXPECT_FALSE(microphone.is_on());
}

TEST(MicrophoneSwitchTest, NeverWhereSomebodyCouldListen) {
    for (const auto moment : {Moment{false, true, Permission::Granted},
                              Moment{true, false, Permission::Granted}}) {
        MicrophoneSwitch microphone;
        EXPECT_TRUE(microphone.press(moment));
        EXPECT_FALSE(microphone.is_on());
        microphone.press(kGood);
        ASSERT_TRUE(microphone.is_on());
        microphone.follow(moment);
        EXPECT_FALSE(microphone.is_on());
        microphone.follow(kGood);
        EXPECT_FALSE(microphone.is_on()) << "only the player switches it on again";
    }
}

}  // namespace
}  // namespace vw::voice
