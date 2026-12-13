#include <VWNexusNet/Net/NetworkSeal.hpp>

#include <gtest/gtest.h>

namespace vw::nexus {
namespace {

class NetworkSealTest : public ::testing::Test {
protected:
    NetworkSealTest() {
        device_.generate();
        memory_.seal = NetworkSeal::make(device_, memory_);
    }

    lnsdk::Identity device_;
    NetworkMemory memory_{"one.example", "key", 12, "chain", true, "world", "anchor", {}};
};

TEST_F(NetworkSealTest, IsGoodForWhatItWasMadeFor) {
    EXPECT_TRUE(NetworkSeal::is_good(device_, memory_));
    memory_.server = "two.example";
    memory_.world = "another";
    EXPECT_TRUE(NetworkSeal::is_good(device_, memory_)) << "these are no secret of the network";
}

TEST_F(NetworkSealTest, IsBadOnceAnythingIsChanged) {
    const auto is_good_after = [this](auto change) {
        auto memory = memory_;
        change(memory);
        return NetworkSeal::is_good(device_, memory);
    };
    EXPECT_FALSE(is_good_after([](auto& memory) { memory.genesis_key = "other"; }));
    EXPECT_FALSE(is_good_after([](auto& memory) { ++memory.epoch; }));
    EXPECT_FALSE(is_good_after([](auto& memory) { memory.chain = "other"; }));
    EXPECT_FALSE(is_good_after([](auto& memory) { memory.anchor = "other"; }));
    EXPECT_FALSE(is_good_after([](auto& memory) { memory.seal.clear(); }));
    EXPECT_FALSE(is_good_after([](auto& memory) { memory.seal = "nonsense"; }));
}

TEST_F(NetworkSealTest, IsBadFromAnotherDevice) {
    lnsdk::Identity other;
    other.generate();
    EXPECT_FALSE(NetworkSeal::is_good(other, memory_));
}

TEST_F(NetworkSealTest, SaysNothingWithoutAnAnchor) {
    memory_.anchor.clear();
    memory_.seal = NetworkSeal::make(device_, memory_);
    EXPECT_FALSE(NetworkSeal::is_good(device_, memory_));
}

}  // namespace
}  // namespace vw::nexus
