#include <VWVoice/Microphone/PrivateMicrophone.hpp>
#include <gtest/gtest.h>

namespace vw::voice {
namespace {

TEST(PrivateMicrophoneTest, OnlyPublicSamplesReachTheWorldAndPlaybackIsDiscarded) {
    SampleRing world;
    PrivateMicrophone mic;
    const std::array<float, 1> public_sound{0.1F};
    const std::array<float, 1> question{0.6F};
    const std::array<float, 1> reply{0.9F};
    mic.hear(world, public_sound);
    mic.route = PrivateMicrophone::Route::Listen;
    mic.hear(world, question);
    mic.route = PrivateMicrophone::Route::Quiet;
    mic.hear(world, reply);
    mic.route = PrivateMicrophone::Route::ResumeWorld;
    mic.resume_world([&] { mic.hear(world, reply); });
    mic.hear(world, public_sound);
    std::array<float, 8> out{};
    ASSERT_EQ(world.read(out), 2U);
    EXPECT_EQ(out[0], public_sound[0]);
    EXPECT_EQ(out[1], public_sound[0]);
    ASSERT_EQ(mic.samples.read(out), 1U);
    EXPECT_EQ(out[0], question[0]);
}

TEST(PrivateMicrophoneTest, StartingAnotherPrivateTurnWhileTheOldDeviceClosesStaysPrivate) {
    PrivateMicrophone mic;
    mic.route = PrivateMicrophone::Route::ResumeWorld;
    mic.resume_world([&] { mic.route = PrivateMicrophone::Route::Listen; });
    EXPECT_EQ(mic.route.load(), PrivateMicrophone::Route::Listen);
}

}  // namespace
}  // namespace vw::voice
