#include <VWPairing/Keeping/Pair.hpp>

#include <gtest/gtest.h>

namespace vw::pairing {
namespace {

Pair one() {
    Pair pair{.other = DeviceKind::Tablet, .paired_at = 1'796'000'123};
    pair.keys.session.fill(1);
    pair.keys.hint.fill(2);
    pair.keys.name.fill(3);
    return pair;
}

TEST(PairTest, ComesBackAsItWasKept) {
    const auto pair = one();
    const auto bytes = pair.to_bytes();
    ASSERT_EQ(bytes.size(), Pair::kBytes);
    EXPECT_EQ(Pair::from_bytes(pair.keys.name, bytes), pair);
}

TEST(PairTest, RefusesWhatAnotherVersionWrote) {
    auto bytes = one().to_bytes();
    bytes[0] = 2;
    EXPECT_FALSE(Pair::from_bytes({}, bytes));
    bytes[0] = 1;
    bytes.pop_back();
    EXPECT_FALSE(Pair::from_bytes({}, bytes));
}

}  // namespace
}  // namespace vw::pairing
