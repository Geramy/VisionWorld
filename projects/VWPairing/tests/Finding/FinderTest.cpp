#include <VWPairing/Finding/Announcer.hpp>
#include <VWPairing/Finding/Finder.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <thread>

namespace vw::pairing {
namespace {

using namespace std::chrono_literals;

/// With the system's own Bonjour service, on this machine's network.
TEST(FinderTest, FindsWhatTheAnnouncerSays) {
    if (HomeAddress::all().empty()) {
        GTEST_SKIP() << "no network";
    }
    const Bytes said{0x11, 7, 0, 255, 61};
    const auto name = "vwtest" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    Announcer announcer;
    Finder finder;
    ASSERT_TRUE(announcer.say(said, name, 47123));
    finder.start();
    ASSERT_TRUE(finder.is_looking());
    const auto is_there = [&] {
        return std::ranges::any_of(finder.glasses(), [&](const auto& each) {
            return each.said == said && each.address.port() == 47123;
        });
    };
    const auto wait_until = [&](bool wanted) {
        for (int i = 0; i < 1000 && is_there() != wanted; ++i) {
            announcer.advance();
            finder.advance();
            std::this_thread::sleep_for(10ms);
        }
        return is_there() == wanted;
    };
    EXPECT_TRUE(wait_until(true));
    EXPECT_FALSE(announcer.is_outdated());
    announcer.stop();
    EXPECT_TRUE(wait_until(false));
}

}  // namespace
}  // namespace vw::pairing
