#include <VWClientCore/Speech/Speech.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using namespace std::chrono_literals;

constexpr TimePoint kStart{};

TEST(SpeechTest, LongerTextsStayLonger) {
    EXPECT_GT(Speech::seconds_for("Hi"), 2.0F);
    EXPECT_GT(Speech::seconds_for("Shall we walk to the lake?"), Speech::seconds_for("Hi") + 1.0F);
    EXPECT_FLOAT_EQ(Speech::seconds_for(std::string(500, 'a')), 10.0F);
}

TEST(SpeechTest, CountsCharactersAndNotBytes) {
    EXPECT_FLOAT_EQ(Speech::seconds_for("\xC3\xBC\xC3\xBC"), Speech::seconds_for("uu"));
}

TEST(SpeechTest, ComesAndGoesGently) {
    const Speech speech{{.speaker = {}, .text = "Hi", .heard_at = kStart}};
    EXPECT_FLOAT_EQ(speech.opacity(kStart), 0.0F);
    EXPECT_FALSE(speech.is_over(kStart));
    EXPECT_FLOAT_EQ(speech.opacity(kStart + 1s), 1.0F);
    EXPECT_LT(speech.opacity(kStart + 2500ms), 1.0F);
    EXPECT_TRUE(speech.is_over(kStart + 3s));
}

TEST(SpeechTest, TakesItsFirstPlaceAtOnceAndLaterOnesGently) {
    Speech speech{{.speaker = {}, .text = "Hi", .heard_at = kStart}};
    speech.make_room(0.5F, 0.011F);
    EXPECT_FLOAT_EQ(speech.lift_metres(), 0.5F);
    speech.make_room(0.0F, 0.011F);
    EXPECT_GT(speech.lift_metres(), 0.4F);
    for (int frame = 0; frame < 180; ++frame) {
        speech.make_room(0.0F, 0.011F);
    }
    EXPECT_NEAR(speech.lift_metres(), 0.0F, 0.001F);
}

TEST(SpeechTest, FadesWhereEveryPlaceWouldCoverAFace) {
    Speech speech{{.speaker = {}, .text = "Hi", .heard_at = kStart}};
    speech.make_room(0.2F, 0.011F);
    EXPECT_FLOAT_EQ(speech.room_opacity(), 1.0F);
    for (int frame = 0; frame < 180; ++frame) {
        speech.make_room(std::nullopt, 0.011F);
    }
    EXPECT_NEAR(speech.room_opacity(), 0.0F, 0.001F);
    EXPECT_FLOAT_EQ(speech.lift_metres(), 0.2F) << "it does not jump while it fades";
}

}  // namespace
}  // namespace vw::client
