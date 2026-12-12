#include <VWNexusNet/Desk/CodePlaces.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <deque>
#include <string>
#include <utility>

namespace vw::nexus {
namespace {

using Verdict = CodePlaces::Verdict;
using std::chrono::seconds;

constexpr CodePlaces::TimePoint kStart{};

/// Nexus as it is at kLinkTokenMaxPerOwner: it refuses the 65th code that lives.
class Nexus {
public:
    [[nodiscard]] bool gives(CodePlaces::TimePoint now) {
        std::erase_if(live_, [now](auto made_at) { return now - made_at >= seconds{60}; });
        live_.push_back(now);
        return live_.size() <= 64;
    }

private:
    std::deque<CodePlaces::TimePoint> live_;
};

/// `greedy` addresses ask every second for ten minutes and use no code, while someone
/// new comes every ten seconds. Returns the longest that one of those had to wait.
seconds longest_wait(int greedy) {
    CodePlaces places{{}};
    Nexus nexus;
    std::deque<std::pair<std::string, CodePlaces::TimePoint>> newcomers;
    seconds longest{0};
    const auto gets_one = [&](const std::string& from, CodePlaces::TimePoint now) {
        const auto verdict = places.ask(from, now);
        EXPECT_TRUE(verdict != Verdict::Yes || nexus.gives(now));
        return verdict == Verdict::Yes;
    };
    for (auto now = kStart; now < kStart + seconds{600}; now += seconds{1}) {
        for (auto number = 0; number < greedy; ++number) {
            static_cast<void>(gets_one("greedy " + std::to_string(number), now));
        }
        if ((now - kStart) % seconds{10} == seconds{9}) {
            newcomers.emplace_back("new " + std::to_string((now - kStart).count()), now);
        }
        std::erase_if(newcomers, [&](const auto& newcomer) {
            const auto is_served = gets_one(newcomer.first, now);
            longest = std::max(longest, std::chrono::duration_cast<seconds>(now - newcomer.second));
            return is_served;
        });
    }
    return longest;
}

TEST(CodePlacesTest, AFewGreedyAddressesMakeNobodyWait) {
    for (const auto greedy : {4, 6, 20, 50}) {
        EXPECT_EQ(longest_wait(greedy), seconds{0}) << greedy;
    }
}

TEST(CodePlacesTest, EachGetsAFewAndThenMoreWhenTheyHaveEnded) {
    CodePlaces places{{}};
    for (auto count = 0; count < 3; ++count) {
        EXPECT_EQ(places.ask("someone", kStart), Verdict::Yes);
    }
    EXPECT_EQ(places.ask("someone", kStart + seconds{61}), Verdict::No);
    EXPECT_EQ(places.ask("someone", kStart + seconds{62}), Verdict::Yes);
}

TEST(CodePlacesTest, GivesNoSecondCodeInACrowd) {
    CodePlaces places{{.places = 4, .places_of_each = 3, .crowded = 2}};
    EXPECT_EQ(places.ask("first", kStart), Verdict::Yes);
    EXPECT_EQ(places.ask("first", kStart), Verdict::Yes);
    EXPECT_EQ(places.ask("first", kStart), Verdict::No);
    EXPECT_EQ(places.ask("second", kStart), Verdict::Yes);
    EXPECT_EQ(places.ask("second", kStart), Verdict::No);
    EXPECT_EQ(places.ask("third", kStart), Verdict::Yes);
    EXPECT_EQ(places.ask("fourth", kStart), Verdict::Later);
    EXPECT_EQ(places.ask("fourth", kStart + seconds{62}), Verdict::Yes);
}

}  // namespace
}  // namespace vw::nexus
