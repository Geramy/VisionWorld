#include "FileOfTest.hpp"
#include "StandInNetwork.hpp"

#include <VWNexusNet/Net/NexusSession.hpp>

#include <gtest/gtest.h>

namespace vw::nexus {
namespace {

/// An app that is started again and again on the same device.
class NexusSessionTest : public ::testing::Test {
protected:
    NexusSessionTest() {
        std::filesystem::create_directories(directory_);
        std::filesystem::remove(file_);
        network_.emplace(directory_);
        device_.generate();
    }

    /// How often the app went through the whole list of servers for it.
    int walks_of_a_start() {
        const auto before = network_->count_walks();
        NexusSession session{network_->settings(), {device_, "app", file_}};
        static_cast<void>(session.join());
        return network_->count_walks() - before;
    }

    const std::filesystem::path directory_ = test::FileOfTest::named("network");
    const std::filesystem::path file_ = directory_ / "network.json";
    std::optional<test::StandInNetwork> network_;
    lnsdk::Identity device_;
};

TEST_F(NexusSessionTest, ALaterStartGoesOnWhereTheLastOneStopped) {
    EXPECT_EQ(walks_of_a_start(), 1);
    const auto memory = NetworkMemory::read(file_);
    EXPECT_EQ(memory.epoch, test::StandInNetwork::kEpochs);
    EXPECT_EQ(walks_of_a_start(), 0);
    EXPECT_EQ(NetworkMemory::read(file_), memory);
}

TEST_F(NexusSessionTest, ChecksEverythingAgainWhenSomebodyElseWroteTheFile) {
    EXPECT_EQ(walks_of_a_start(), 1);
    const auto good = NetworkMemory::read(file_);
    for (const auto field : {&NetworkMemory::anchor, &NetworkMemory::seal}) {
        auto changed = good;
        (changed.*field).front() = (changed.*field).front() == '0' ? '1' : '0';
        changed.write(file_);
        EXPECT_EQ(walks_of_a_start(), 1);
        EXPECT_EQ(NetworkMemory::read(file_), good) << "it was not put right";
    }
}

TEST_F(NexusSessionTest, TakesOverWhatAnEarlierAppRemembered) {
    EXPECT_EQ(walks_of_a_start(), 1);
    auto earlier = NetworkMemory::read(file_);
    earlier.anchor.clear();
    earlier.seal.clear();
    earlier.write(file_);
    EXPECT_EQ(walks_of_a_start(), 1);
    EXPECT_EQ(walks_of_a_start(), 0);
}

}  // namespace
}  // namespace vw::nexus
