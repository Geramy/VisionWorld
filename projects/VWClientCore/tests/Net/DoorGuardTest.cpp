#include <VWClientCore/Net/DoorGuard.hpp>

#include <gtest/gtest.h>

#include <atomic>
#include <future>
#include <stdexcept>
#include <thread>

namespace vw::client {
namespace {

using Clock = std::chrono::steady_clock;
using std::chrono::milliseconds;
using std::chrono::seconds;

/// What all doors of a test have done.
struct Diary {
    std::atomic<int> made = 0;
    std::atomic<int> gone = 0;
    std::atomic<int> sleeps = 0;
    /// Never ready in a call that hangs, until the test is over.
    std::promise<void> end;
    std::shared_future<void> never = end.get_future().share();
};

struct FakeDoor {
    /// Knows which door it came from.
    using Transport = int;

    FakeDoor(std::shared_ptr<Diary> its_diary, std::shared_ptr<DoorSteps> its_steps)
        : diary(std::move(its_diary)), steps(std::move(its_steps)), number(++diary->made) {}
    ~FakeDoor() { ++diary->gone; }

    void sleep() {
        ++diary->sleeps;
        if (sleeps_badly) {
            diary->never.wait();
        }
    }

    std::shared_ptr<Diary> diary;
    std::shared_ptr<DoorSteps> steps;
    int number;
    std::atomic<bool> sleeps_badly = false;
};

class DoorGuardTest : public testing::Test {
protected:
    ~DoorGuardTest() override { diary_->end.set_value(); }

    static int enter(FakeDoor& door) { return door.number; }

    template <typename Condition>
    static bool soon(Condition condition) {
        for (const auto end = Clock::now() + seconds{5}; Clock::now() < end;) {
            if (condition()) {
                return true;
            }
            std::this_thread::sleep_for(milliseconds{5});
        }
        return false;
    }

    std::shared_ptr<Diary> diary_ = std::make_shared<Diary>();
    std::mutex mutex_;
    std::vector<std::string> log_;
    DoorTimes times_{milliseconds{300}, milliseconds{600}, milliseconds{100}, seconds{2}};
    DoorGuard<FakeDoor> guard_{
        [diary = diary_](const auto& steps) { return std::make_shared<FakeDoor>(diary, steps); },
        [this](std::string_view line) {
            const std::scoped_lock lock{mutex_};
            log_.emplace_back(line);
        },
        times_};
    std::stop_token no_stop_;
};

TEST_F(DoorGuardTest, KeepsTheDoorFromVisitToVisit) {
    EXPECT_EQ(guard_.open(no_stop_, enter), 1);
    EXPECT_EQ(guard_.open(no_stop_, enter), 1);
    EXPECT_EQ(diary_->gone, 0);
}

TEST_F(DoorGuardTest, ACallThatNeverReturnsCostsItsDoorAndNotThePlayersTime) {
    std::promise<void> release;
    std::atomic<bool> went_on = false;
    const auto began = Clock::now();
    EXPECT_THROW(static_cast<void>(guard_.open(
                     no_stop_,
                     [&, let_go = release.get_future().share()](FakeDoor& door) {
                         door.steps->tell("Waking the tunnel");
                         let_go.wait();
                         door.steps->tell("Asking a world server");
                         went_on = true;
                         return door.number;
                     })),
                 StillClosed);
    EXPECT_LT(Clock::now() - began, seconds{2});
    EXPECT_EQ(guard_.open(no_stop_, enter), 2) << "the next way in has a door of its own";
    EXPECT_TRUE(soon([&] { return diary_->sleeps >= 2; })) << "its sockets have to stay closed";
    EXPECT_EQ(diary_->gone, 0);
    release.set_value();
    EXPECT_TRUE(soon([&] { return diary_->gone == 1; }));
    EXPECT_FALSE(went_on) << "nobody waits for it any more";
    const std::scoped_lock lock{mutex_};
    EXPECT_EQ(log_, (std::vector<std::string>{
                        "Waking the tunnel",
                        "The next way in starts afresh: nothing for 0 s after \"Waking the tunnel\""}));
}

TEST_F(DoorGuardTest, TriesAgainAndAgainWhenEachCallHangs) {
    for (int i = 0; i < 3; ++i) {
        EXPECT_THROW(static_cast<void>(guard_.open(no_stop_, [never = diary_->never](FakeDoor&) {
            never.wait();
            return 0;
        })), StillClosed);
    }
    EXPECT_EQ(guard_.open(no_stop_, enter), 4);
}

TEST_F(DoorGuardTest, WaitsAsLongAsThereAreSteps) {
    EXPECT_EQ(guard_.open(no_stop_, [](FakeDoor& door) {
        for (int i = 0; i < 5; ++i) {
            std::this_thread::sleep_for(milliseconds{150});
            door.steps->tell("One more");
        }
        return door.number;
    }), 1);
}

TEST_F(DoorGuardTest, AnAppThatIsStoppedNeverWaitsForADoor) {
    EXPECT_EQ(guard_.open(no_stop_, [](FakeDoor& door) {
        door.sleeps_badly = true;
        return door.number;
    }), 1);
    const auto began = Clock::now();
    guard_.sleep(milliseconds{50});
    EXPECT_LT(Clock::now() - began, seconds{1});
    EXPECT_EQ(guard_.open(no_stop_, enter), 2);
}

TEST_F(DoorGuardTest, SleepingKeepsTheDoor) {
    guard_.sleep(seconds{1});
    EXPECT_EQ(guard_.open(no_stop_, enter), 1);
    guard_.sleep(seconds{1});
    EXPECT_EQ(diary_->sleeps, 1);
    EXPECT_EQ(guard_.open(no_stop_, enter), 1);
}

TEST_F(DoorGuardTest, TwoFailuresInARowNeedAnotherDoor) {
    const auto fail = [](FakeDoor&) -> int { throw std::runtime_error("broken"); };
    EXPECT_THROW(static_cast<void>(guard_.open(no_stop_, fail)), std::runtime_error);
    EXPECT_EQ(guard_.open(no_stop_, enter), 1);
    EXPECT_THROW(static_cast<void>(guard_.open(no_stop_, fail)), std::runtime_error);
    EXPECT_THROW(static_cast<void>(guard_.open(no_stop_, fail)), std::runtime_error);
    EXPECT_EQ(guard_.open(no_stop_, enter), 2);
    EXPECT_TRUE(soon([&] { return diary_->gone == 1; }));
}

TEST_F(DoorGuardTest, WithoutANetworkTheDoorStaysAndSaysEachThingOnce) {
    for (int i = 0; i < 5; ++i) {
        EXPECT_THROW(static_cast<void>(guard_.open(no_stop_, [](FakeDoor& door) -> int {
            door.steps->tell("Looking whether the network is there");
            throw NetworkAway("the network is away");
        })), NetworkAway);
    }
    EXPECT_EQ(guard_.open(no_stop_, enter), 1);
    const std::scoped_lock lock{mutex_};
    EXPECT_EQ(log_.size(), 2U);
}

TEST_F(DoorGuardTest, APlayerWhoLeavesWaitsForNothing) {
    std::stop_source stop;
    const std::jthread player{[&] {
        std::this_thread::sleep_for(milliseconds{50});
        stop.request_stop();
    }};
    const auto began = Clock::now();
    EXPECT_THROW(static_cast<void>(guard_.open(stop.get_token(),
                                               [never = diary_->never](FakeDoor&) {
                                                   never.wait();
                                                   return 0;
                                               })),
                 StillClosed);
    EXPECT_LT(Clock::now() - began, milliseconds{250});
}

}  // namespace
}  // namespace vw::client
