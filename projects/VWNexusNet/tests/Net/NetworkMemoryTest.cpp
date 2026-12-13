#include "FileOfTest.hpp"

#include <VWNexusNet/Net/NetworkMemory.hpp>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include <fstream>
#include <sstream>

namespace vw::nexus {
namespace {

class NetworkMemoryTest : public ::testing::Test {
protected:
    std::filesystem::path file_ = test::FileOfTest::named("network.json");
};

TEST_F(NetworkMemoryTest, ReadsWhatItWrites) {
    const NetworkMemory memory{"one.example", "key", 12, "chain", true, "world", "anchor", "seal"};
    memory.write(file_);
    EXPECT_EQ(NetworkMemory::read(file_), memory);
}

TEST_F(NetworkMemoryTest, ReadsWhatAnEarlierAppWrote) {
    const NetworkMemory memory{"one.example", "key", 12, "chain", true, {}};
    memory.write(file_);
    std::stringstream text;
    text << std::ifstream{file_}.rdbuf();
    auto earlier = nlohmann::json::parse(text.str());
    for (const auto* later : {"world", "tier1_anchor", "seal"}) {
        earlier.erase(later);
    }
    std::ofstream{file_} << earlier;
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
