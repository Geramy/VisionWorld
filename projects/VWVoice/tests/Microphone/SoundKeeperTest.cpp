#include <VWVoice/Microphone/SoundKeeper.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>
#include <deque>
#include <string>
#include <vector>

namespace vw::voice {
namespace {

using namespace std::chrono_literals;
using Kind = SoundNews::Kind;

/// Stops as the system stops a real one.
class StandIn {
public:
    std::string start(bool with_microphone) {
        ++starts;
        has_microphone = with_microphone;
        return begin();
    }
    std::string resume() {
        ++resumes;
        return begin();
    }
    void stop() { is_on = has_microphone = false; }
    [[nodiscard]] bool is_running() const { return is_on; }
    [[nodiscard]] std::uint64_t samples_heard() const { return samples; }
    std::optional<SoundNews> take_news() {
        if (news.empty()) {
            return std::nullopt;
        }
        auto first = news.front();
        news.pop_front();
        return first;
    }

    /// The time goes on by 5 ms.
    void live() {
        if (!is_on) {
            return;
        }
        if (breaks > 0) {
            --breaks;
            is_on = false;
            news.push_back({Kind::Changed, "another format"});
        } else if (has_microphone && !is_deaf) {
            samples += 240;
        }
    }
    void interrupt(Kind kind = Kind::Interrupted) {
        is_on = false;
        news.push_back({kind, "interrupted"});
    }

    /// So many starts end at once.
    int breaks = 0;
    bool is_deaf = false;
    bool is_taken = false;
    int starts = 0;
    int resumes = 0;
    bool is_on = false;
    bool has_microphone = false;
    std::uint64_t samples = 0;
    std::deque<SoundNews> news;

private:
    std::string begin() {
        samples = 0;
        is_on = !is_taken;
        return is_taken ? "it is taken" : "";
    }
};

class SoundKeeperTest : public testing::Test {
protected:
    using State = SoundKeeper<StandIn>::State;

    void live(std::chrono::milliseconds time) {
        for (const auto end = now_ + time; now_ < end; now_ += 5ms) {
            device_.live();
            keeper_.tend(now_);
        }
    }

    StandIn device_;
    std::vector<std::string> log_;
    SoundKeeper<StandIn> keeper_{device_, [this](const std::string& line) { log_.push_back(line); }};
    TimePoint now_{};
};

TEST_F(SoundKeeperTest, AChangeRightAfterTheStartDoesNotEndIt) {
    device_.breaks = 1;
    EXPECT_EQ(keeper_.start(true), "");
    EXPECT_FALSE(keeper_.is_ready());
    live(30ms);
    EXPECT_TRUE(keeper_.is_ready());
    EXPECT_TRUE(device_.has_microphone);
    EXPECT_EQ(device_.starts, 1);
    EXPECT_EQ(device_.resumes, 1);
    ASSERT_GE(log_.size(), 2U);
    EXPECT_EQ(log_.front(), "another format");
    live(1h);
    EXPECT_TRUE(keeper_.is_ready());
    EXPECT_EQ(device_.resumes, 1);
}

TEST_F(SoundKeeperTest, SeveralChangesAreOverWithinASecond) {
    device_.breaks = 6;
    EXPECT_EQ(keeper_.start(true), "");
    live(1s);
    EXPECT_TRUE(keeper_.is_ready());
    // As it was did not help, so it was made anew.
    EXPECT_GT(device_.starts, 1);
}

TEST_F(SoundKeeperTest, GivesUpOnOneThatNeverStaysOn) {
    device_.breaks = 1'000;
    EXPECT_EQ(keeper_.start(true), "");
    live(10s);
    EXPECT_EQ(keeper_.state(), State::Lost);
    EXPECT_FALSE(device_.has_microphone);
    EXPECT_LE(device_.starts + device_.resumes, 11);
}

TEST_F(SoundKeeperTest, AChangeNowAndThenIsForgotten) {
    EXPECT_EQ(keeper_.start(true), "");
    for (int i = 0; i < 50; ++i) {
        live(3s);
        device_.breaks = 1;
    }
    live(3s);
    EXPECT_TRUE(keeper_.is_ready());
    EXPECT_EQ(device_.starts, 1);
}

TEST_F(SoundKeeperTest, TheMicrophoneComesBackAfterACall) {
    EXPECT_EQ(keeper_.start(true), "");
    live(1s);
    device_.is_taken = true;
    device_.interrupt();
    live(25s);
    EXPECT_EQ(keeper_.state(), State::Waiting);
    EXPECT_FALSE(keeper_.is_ready());
    device_.is_taken = false;
    device_.news.push_back({Kind::InterruptionOver, "over"});
    live(50ms);
    EXPECT_TRUE(keeper_.is_ready());
    EXPECT_TRUE(device_.has_microphone);
}

TEST_F(SoundKeeperTest, ComesBackAlthoughNobodySaysThatTheCallIsOver) {
    EXPECT_EQ(keeper_.start(true), "");
    device_.interrupt();
    live(9s);
    EXPECT_EQ(keeper_.state(), State::Waiting);
    live(2s);
    EXPECT_TRUE(keeper_.is_ready());
}

TEST_F(SoundKeeperTest, AStopDuringACallIsFinal) {
    EXPECT_EQ(keeper_.start(true), "");
    device_.interrupt();
    live(1s);
    keeper_.stop();
    device_.news.push_back({Kind::InterruptionOver, "over"});
    live(1min);
    EXPECT_EQ(keeper_.state(), State::Off);
    EXPECT_FALSE(device_.is_on);
}

TEST_F(SoundKeeperTest, StaysOffAfterTheHeadsetWasTakenOff) {
    EXPECT_EQ(keeper_.start(true), "");
    live(1s);
    device_.interrupt(Kind::PlayerGone);
    live(1min);
    EXPECT_EQ(keeper_.state(), State::PlayerGone);
    EXPECT_FALSE(device_.is_on);
}

TEST_F(SoundKeeperTest, MakesADeafMicrophoneAnew) {
    device_.is_deaf = true;
    EXPECT_EQ(keeper_.start(true), "");
    live(1s);
    EXPECT_FALSE(keeper_.is_ready());
    EXPECT_EQ(device_.starts, 1);
    live(1'100ms);
    EXPECT_EQ(device_.starts, 2);
    device_.is_deaf = false;
    live(50ms);
    EXPECT_TRUE(keeper_.is_ready());
}

TEST_F(SoundKeeperTest, LoudspeakersNeedNoMicrophone) {
    EXPECT_EQ(keeper_.start(false), "");
    EXPECT_TRUE(keeper_.is_ready());
    live(1min);
    EXPECT_EQ(device_.starts, 1);
}

TEST_F(SoundKeeperTest, BeginsAnewWithTheSystemsSoundServices) {
    EXPECT_EQ(keeper_.start(true), "");
    live(1s);
    device_.interrupt(Kind::Reset);
    live(50ms);
    EXPECT_EQ(device_.starts, 2);
    EXPECT_TRUE(keeper_.is_ready());
}

TEST_F(SoundKeeperTest, SaysWhatWentWrongAtTheStart) {
    device_.is_taken = true;
    EXPECT_EQ(keeper_.start(true), "it is taken");
    EXPECT_EQ(keeper_.state(), State::Off);
}

}  // namespace
}  // namespace vw::voice
