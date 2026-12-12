#include <VWNexusNet/Keeper/WorldRegister.hpp>

#include <gtest/gtest.h>

#include <fstream>

namespace vw::nexus {
namespace {

class WorldRegisterTest : public ::testing::Test {
protected:
    WorldRegisterTest() { std::filesystem::remove(file_); }

    [[nodiscard]] BanList bans(const PublicKey& device) const {
        const auto file = std::filesystem::path{::testing::TempDir()} / "register-bans.txt";
        std::ofstream{file} << device.fingerprint() << '\n';
        return BanList::read(file);
    }

    const std::filesystem::path file_ =
        std::filesystem::path{::testing::TempDir()} / "worlds.txt";
    const PublicKey first_{PublicKey::Bytes{1}};
    const PublicKey second_{PublicKey::Bytes{2}};
};

TEST_F(WorldRegisterTest, KeepsWhoCameFirst) {
    {
        WorldRegister worlds{file_, 1};
        EXPECT_TRUE(worlds.enter(first_));
        EXPECT_TRUE(worlds.enter(first_));
        EXPECT_FALSE(worlds.enter(second_));
    }
    const WorldRegister later{file_, 1};
    EXPECT_TRUE(later.has(first_));
    EXPECT_FALSE(later.has(second_));
    using std::filesystem::perms;
    EXPECT_EQ(std::filesystem::status(file_).permissions(), perms::owner_read | perms::owner_write);
}

TEST_F(WorldRegisterTest, ABannedServerMakesRoom) {
    WorldRegister worlds{file_, 1};
    EXPECT_TRUE(worlds.enter(first_));
    worlds.strike(bans(second_));
    EXPECT_TRUE(worlds.has(first_));
    worlds.strike(bans(first_));
    EXPECT_TRUE(worlds.enter(second_));
    EXPECT_FALSE((WorldRegister{file_, 1}.has(first_)));
}

TEST_F(WorldRegisterTest, DoesNotPretendToHaveWritten) {
    WorldRegister worlds{"/nowhere/worlds.txt", 1};
    EXPECT_THROW(static_cast<void>(worlds.enter(first_)), std::runtime_error);
}

}  // namespace
}  // namespace vw::nexus
