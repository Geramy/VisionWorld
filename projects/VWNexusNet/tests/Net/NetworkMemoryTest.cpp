#include <VWNexusNet/Net/NetworkMemory.hpp>

#include <gtest/gtest.h>

#include <fstream>

namespace vw::nexus {
namespace {

class NetworkMemoryTest : public ::testing::Test {
protected:
    std::filesystem::path file_ = std::filesystem::path{::testing::TempDir()} / "network.json";
};

TEST_F(NetworkMemoryTest, ReadsWhatItWrites) {
    const NetworkMemory memory{"one.example", "key", 12, "chain", true};
    memory.write(file_);
    EXPECT_EQ(NetworkMemory::read(file_), memory);
}

TEST_F(NetworkMemoryTest, ForgetsWhatItCannotRead) {
    for (const auto* text : {"", "{", "[]", "null", "{\"server\":1}"}) {
        std::ofstream{file_} << text;
        EXPECT_EQ(NetworkMemory::read(file_), NetworkMemory{}) << text;
    }
    EXPECT_EQ(NetworkMemory::read("/nowhere/network.json"), NetworkMemory{});
}

}  // namespace
}  // namespace vw::nexus
