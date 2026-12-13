#include <VWClientCore/Speech/SpeechBoard.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using namespace std::chrono_literals;

constexpr TimePoint kStart{};
constexpr PlayerId kAda{1};
constexpr PlayerId kGrace{2};

TEST(SpeechBoardTest, ShowsTheLastThingThatEachHasSaid) {
    SpeechBoard board;
    board.update({{kAda, "One", kStart}, {kGrace, "Two", kStart}, {kAda, "Three", kStart}}, kStart);
    ASSERT_NE(board.above(kAda), nullptr);
    EXPECT_EQ(board.above(kAda)->text(), "Three");
    EXPECT_EQ(board.above(kGrace)->text(), "Two");
    EXPECT_EQ(board.above(PlayerId{3}), nullptr);
}

TEST(SpeechBoardTest, ForgetsWhatIsOld) {
    SpeechBoard board;
    board.update({{kAda, "Hi", kStart}}, kStart);
    board.update({{kGrace, "Too late", kStart}}, kStart + 1min);
    EXPECT_TRUE(board.is_empty());
}

}  // namespace
}  // namespace vw::client
