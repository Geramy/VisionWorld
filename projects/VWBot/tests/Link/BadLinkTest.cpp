#include <VWBot/Link/BadLink.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <stdexcept>
#include <vector>

namespace vw::bot {
namespace {

using namespace std::chrono_literals;

constexpr TimePoint kStart{1000s};
constexpr int kMany = 20'000;

/// When each of many datagrams arrives that are sent 10 ms apart.
std::vector<std::optional<TimePoint>> send_many(const LinkQuality& quality, std::uint32_t seed) {
    BadLink link{quality, seed, kStart};
    std::vector<std::optional<TimePoint>> arrivals;
    for (int i = 0; i < kMany; ++i) {
        arrivals.push_back(link.datagram_arrives(kStart + i * 10ms));
    }
    return arrivals;
}

int runs_of_lost(const std::vector<std::optional<TimePoint>>& arrivals) {
    auto runs = 0;
    for (std::size_t i = 1; i < arrivals.size(); ++i) {
        runs += !arrivals[i] && arrivals[i - 1] ? 1 : 0;
    }
    return runs;
}

TEST(BadLinkTest, TheSameSeedGivesTheSameLink) {
    const auto lossy = LinkQuality::named("lossy");
    EXPECT_EQ(send_many(lossy, 7), send_many(lossy, 7));
    EXPECT_NE(send_many(lossy, 7), send_many(lossy, 8));
}

TEST(BadLinkTest, LosesTheShareItShouldAndInRowsAsLongAsTheyShouldBe) {
    for (const auto* name : {"fair", "lossy", "bursty"}) {
        const auto quality = LinkQuality::named(name);
        const auto arrivals = send_many(quality, 1);
        const auto lost = std::ranges::count_if(
            arrivals, [](const auto& arrival) { return !arrival; });
        EXPECT_NEAR(static_cast<double>(lost) / kMany, quality.loss, quality.loss / 4) << name;
        EXPECT_NEAR(static_cast<double>(lost) / runs_of_lost(arrivals), quality.lost_in_a_row,
                    quality.lost_in_a_row / 4)
            << name;
    }
}

TEST(BadLinkTest, DatagramsTakeTheirTimeAndOvertakeEachOther) {
    const auto quality = LinkQuality::named("lossy");
    const auto arrivals = send_many(quality, 1);
    auto overtaken = 0;
    std::optional<TimePoint> latest;
    for (int i = 0; i < kMany; ++i) {
        if (const auto arrival = arrivals[static_cast<std::size_t>(i)]) {
            const auto took = *arrival - (kStart + i * 10ms);
            EXPECT_GE(took, quality.delay);
            EXPECT_LE(took, quality.delay + quality.jitter);
            overtaken += latest && *arrival < *latest ? 1 : 0;
            latest = std::max(latest.value_or(*arrival), *arrival);
        }
    }
    EXPECT_GT(overtaken, kMany / 10);
}

TEST(BadLinkTest, AStreamLosesNothingAndKeepsItsOrder) {
    BadLink link{LinkQuality::named("bursty"), 1, kStart};
    auto last = kStart;
    auto longest = Duration{};
    for (int i = 0; i < kMany; ++i) {
        const auto now = kStart + i * 10ms;
        const auto arrival = link.stream_arrives(now);
        EXPECT_GE(arrival, last);
        last = arrival;
        longest = std::max(longest, arrival - now);
    }
    EXPECT_GT(longest, 200ms) << "what is lost has to be sent again";
}

TEST(BadLinkTest, NothingPassesDuringABreak) {
    const auto quality = LinkQuality::named("breaking");
    BadLink link{quality, 1, kStart};
    const auto breaks_at = kStart + quality.break_after;
    EXPECT_TRUE(link.datagram_arrives(breaks_at - 1ms));
    EXPECT_FALSE(link.datagram_arrives(breaks_at));
    EXPECT_GT(link.stream_arrives(breaks_at), breaks_at + quality.break_length);
    EXPECT_TRUE(link.datagram_arrives(breaks_at + quality.break_length));
}

TEST(BadLinkTest, KnowsItsNames) {
    EXPECT_THROW(static_cast<void>(LinkQuality::named("perfect")), std::invalid_argument);
}

}  // namespace
}  // namespace vw::bot
