#include "../Support/Voice.hpp"

#include <VWVoice/Codec/Loudness.hpp>
#include <VWVoice/Trial/SpokenSentence.hpp>

#include <gtest/gtest.h>

namespace vw::voice {
namespace {

double seconds(const std::vector<float>& sound) {
    return static_cast<double>(sound.size()) / kSampleRate;
}

TEST(SpokenSentenceTest, EndsAfterAPauseAndGivesBackOnlyTheWords) {
    SpokenSentence sentence;
    sentence.add(Voice::silence(1.0));
    EXPECT_FALSE(sentence.has_begun());
    sentence.add(Voice::speech(2.0));
    EXPECT_TRUE(sentence.has_begun());
    EXPECT_GT(sentence.loudness(), 0.02F);
    EXPECT_FALSE(sentence.has_ended());
    sentence.add(Voice::silence(1.5));
    EXPECT_TRUE(sentence.has_ended());

    const auto heard = sentence.take_as_heard();
    EXPECT_NEAR(seconds(heard), 2.3, 0.15);
    EXPECT_GT(loudness_of(std::span{heard}.subspan(kSampleRate / 2, kSampleRate)), 0.02F);
}

TEST(SpokenSentenceTest, NeverKeepsMoreThanAFewSeconds) {
    SpokenSentence sentence;
    sentence.add(Voice::speech(20.0));
    EXPECT_TRUE(sentence.has_ended());
    EXPECT_LE(seconds(sentence.take_as_heard()), 6.0);
}

TEST(SpokenSentenceTest, APrivateQuestionWaitsForTheWholeUtterance) {
    SpokenSentence sentence{SpokenSentence::End::PauseAfterSpeech};
    sentence.add(Voice::speech(8.0));
    EXPECT_FALSE(sentence.has_ended());
    sentence.add(Voice::silence(1.5));
    EXPECT_TRUE(sentence.has_ended());
    EXPECT_GT(seconds(sentence.take_as_heard()), 8.0);
}

TEST(SpokenSentenceTest, PrivateListeningIgnoresIsolatedNoisesButKeepsAShortAnswer) {
    SpokenSentence sentence{SpokenSentence::End::PauseAfterSpeech};
    for (int i = 0; i < 6; ++i) {
        sentence.add(Voice::speech(0.04));
        sentence.add(Voice::silence(0.36));
    }
    EXPECT_FALSE(sentence.has_begun());
    sentence.add(Voice::silence(1.5));
    EXPECT_FALSE(sentence.has_ended());
    sentence.add(Voice::speech(0.24));
    sentence.add(Voice::silence(1.5));
    EXPECT_TRUE(sentence.has_ended());
    const auto heard = sentence.take_as_heard();
    EXPECT_GT(seconds(heard), 0.24);
    EXPECT_LT(seconds(heard), 0.65);
}

TEST(SpokenSentenceTest, IsForgottenOnceTaken) {
    SpokenSentence sentence;
    sentence.add(Voice::speech(1.0));
    EXPECT_FALSE(sentence.take_as_heard().empty());
    EXPECT_FALSE(sentence.has_begun());
    EXPECT_TRUE(sentence.take_as_heard().empty());
}

TEST(SpokenSentenceTest, SilenceIsNothing) {
    SpokenSentence sentence;
    sentence.add(Voice::silence(7.0));
    EXPECT_TRUE(sentence.has_ended());
    EXPECT_TRUE(sentence.take_as_heard().empty());
}

}  // namespace
}  // namespace vw::voice
