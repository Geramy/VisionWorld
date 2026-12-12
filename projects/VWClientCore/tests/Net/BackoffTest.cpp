#include <VWClientCore/Net/Backoff.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using std::chrono::seconds;

TEST(BackoffTest, WaitsLongerEachTimeUpToAMinute) {
    Backoff backoff;
    for (const auto expected : {5, 10, 20, 40, 60, 60}) {
        EXPECT_EQ(backoff.next(), seconds{expected});
    }
    backoff.reset();
    EXPECT_EQ(backoff.next(), seconds{5});
}

}  // namespace
}  // namespace vw::client
