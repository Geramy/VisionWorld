#include <VWServer/Nature/AreaLibrary.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <thread>

namespace vw::server {
namespace {

using Need = AreaLibrary::Need;

TEST(AreaLibraryTest, NeverWaitsAndHasTheAreaLater) {
    AreaLibrary library{1};
    EXPECT_EQ(library.find({1, 0}, Need::Later), nullptr);
    for (auto i = 0; i < 6'000 && !library.find({1, 0}, Need::Later); ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds{10});
    }
    EXPECT_NE(library.find({1, 0}, Need::Now), nullptr);
    EXPECT_EQ(library.get({1, 0}), library.find({1, 0}, Need::Now));
}

TEST(AreaLibraryTest, KeepsTheOnesUsedLast) {
    AreaLibrary library{1, 2};
    const auto first = library.get({1, 0});
    static_cast<void>(library.get({2, 0}));
    static_cast<void>(library.get({1, 0}));
    static_cast<void>(library.get({1, 1}));
    EXPECT_EQ(library.find({1, 0}, Need::Later), first);
    EXPECT_EQ(library.find({2, 0}, Need::Later), nullptr);
}

TEST(AreaLibraryTest, GivesUpItsWorkAtTheEnd) {
    const auto before = std::chrono::steady_clock::now();
    {
        AreaLibrary library{1};
        for (std::int64_t x = 0; x < 20; ++x) {
            static_cast<void>(library.find({x, 0}, Need::Later));
        }
    }
    EXPECT_LT(std::chrono::steady_clock::now() - before, std::chrono::seconds{20});
}

}  // namespace
}  // namespace vw::server
