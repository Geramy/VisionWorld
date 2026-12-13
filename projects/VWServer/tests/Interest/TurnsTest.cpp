#include <VWServer/Interest/Turns.hpp>

#include <gtest/gtest.h>

#include <map>
#include <vector>

namespace vw::server {
namespace {

using Next = Turns<2>::Next;

class TurnsTest : public testing::Test {
protected:
    void add(std::uint32_t first, std::uint32_t last, std::size_t pace) {
        for (auto player = first; player <= last; ++player) {
            pace_[player] = pace;
            turns_.add(player, PlayerId{player});
        }
    }
    std::vector<std::uint32_t> go(std::size_t most) {
        std::vector<std::uint32_t> told;
        turns_.go(++tick_, most, [&](const TurnQueue::Entry& entry) -> Next {
            if (pace_[entry.slot] == kGone) {
                return {Next::What::Gone};
            }
            if (pace_[entry.slot] == kSilent) {
                ++asked_;
                return {Next::What::Waits};
            }
            told.push_back(entry.slot);
            return {Next::What::Again, pace_[entry.slot]};
        });
        return told;
    }

    static constexpr std::size_t kGone = 8;
    static constexpr std::size_t kSilent = 9;

    Turns<2> turns_{{1.0F, 4.0F}, 10};
    std::map<std::uint32_t, std::size_t> pace_;
    std::uint32_t tick_ = 100;
    int asked_ = 0;
};

TEST_F(TurnsTest, NobodyAndOne) {
    EXPECT_TRUE(go(5).empty());
    add(1, 1, 0);
    EXPECT_EQ(go(0).size(), 0U);
    EXPECT_EQ(go(5), (std::vector<std::uint32_t>{1}));
    EXPECT_EQ(go(5), (std::vector<std::uint32_t>{1})) << "once in each tick";
}

TEST_F(TurnsTest, EachAtTheirPace) {
    add(1, 2, 0);
    add(3, 4, 1);
    std::map<std::uint32_t, int> times;
    for (int i = 0; i < 40; ++i) {
        for (const auto player : go(10)) {
            ++times[player];
        }
    }
    EXPECT_EQ(times, (std::map<std::uint32_t, int>{{1, 40}, {2, 40}, {3, 10}, {4, 10}}));
}

TEST_F(TurnsTest, WithTooManyAllWaitLongerButNoneIsForgotten) {
    add(1, 1'000, 1);
    std::map<std::uint32_t, std::uint32_t> last;
    for (int i = 0; i < 50; ++i) {
        const auto told = go(100);
        EXPECT_EQ(told.size(), 100U);
        for (const auto player : told) {
            last[player] = tick_;
        }
    }
    ASSERT_EQ(last.size(), 1'000U);
    for (const auto& [player, tick] : last) {
        EXPECT_LT(tick_ - tick, 10U) << player;
    }
}

TEST_F(TurnsTest, TheSameOneIsThereOnlyOnce) {
    add(1, 1, 0);
    add(1, 1, 0);
    EXPECT_EQ(go(5).size(), 1U);
    add(1, 1, 0);
    EXPECT_EQ(go(5).size(), 1U);
}

TEST_F(TurnsTest, TheSilentKeepTheirPlaceAndTakeNobodysTurn) {
    add(1, 3, 0);
    go(5);
    pace_[1] = kSilent;
    pace_[2] = kSilent;
    EXPECT_EQ(go(1), (std::vector<std::uint32_t>{3}));
    EXPECT_EQ(asked_, 2) << "each once in a tick";
    pace_[1] = pace_[2] = 0;
    EXPECT_EQ(go(2), (std::vector<std::uint32_t>{1, 2})) << "they waited longest";
}

TEST_F(TurnsTest, WhoeverIsGoneCanComeBack) {
    add(1, 2, 0);
    go(5);
    pace_[1] = kGone;
    EXPECT_EQ(go(5), (std::vector<std::uint32_t>{2}));
    pace_[1] = 0;
    EXPECT_EQ(go(5), (std::vector<std::uint32_t>{2}));
    add(1, 1, 0);
    EXPECT_EQ(go(1), (std::vector<std::uint32_t>{1})) << "before the others";
}

TEST_F(TurnsTest, WhoeverHurriesIsNext) {
    add(1, 30, 1);
    go(30);
    EXPECT_TRUE(go(30).empty());
    turns_.hurry(PlayerId{17});
    turns_.hurry(PlayerId{99});
    EXPECT_EQ(go(30), (std::vector<std::uint32_t>{17}));
}

}  // namespace
}  // namespace vw::server
