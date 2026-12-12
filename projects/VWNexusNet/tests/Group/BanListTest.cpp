#include <VWNexusNet/Group/BanList.hpp>

#include <gtest/gtest.h>

#include <fstream>

namespace vw::nexus {
namespace {

TEST(BanListTest, HoldsThoseInTheFile) {
    const PublicKey banned{{1}};
    const PublicKey welcome{{2}};
    const auto file = std::filesystem::path{::testing::TempDir()} / "bans.txt";
    std::ofstream{file} << "# who and why\n\n"
                        << banned.fingerprint() << " shouted at people\n";
    const auto list = BanList::read(file);
    EXPECT_FALSE(list.is_empty());
    EXPECT_TRUE(list.has(banned));
    EXPECT_FALSE(list.has(welcome));
}

TEST(BanListTest, BansNobodyWithoutAFile) {
    EXPECT_TRUE(BanList::read("/nowhere/bans.txt").is_empty());
}

TEST(BanListTest, SaysSoWhenItCannotRead) {
    EXPECT_THROW(static_cast<void>(BanList::read(::testing::TempDir())), std::runtime_error);
}

}  // namespace
}  // namespace vw::nexus
