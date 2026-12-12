#include <VWNexusNet/Identity/FileIdentity.hpp>

#include <gtest/gtest.h>

#include <fstream>

namespace vw::nexus {
namespace {

class FileIdentityTest : public ::testing::Test {
protected:
    FileIdentityTest() { std::filesystem::remove(file_); }

    std::filesystem::path file_ = std::filesystem::path{::testing::TempDir()} / "identity.json";
};

TEST_F(FileIdentityTest, KeepsTheSameIdentityWhereOnlyItsUserCanReadIt) {
    const auto made = FileIdentity::load_or_create(file_);
    EXPECT_TRUE(made.is_valid());
    EXPECT_EQ(FileIdentity::load_or_create(file_).public_key(), made.public_key());
    EXPECT_EQ(std::filesystem::status(file_).permissions(),
              std::filesystem::perms::owner_read | std::filesystem::perms::owner_write);
}

TEST_F(FileIdentityTest, DoesNotReplaceADamagedOne) {
    std::ofstream{file_} << "{";
    EXPECT_THROW(static_cast<void>(FileIdentity::load_or_create(file_)), std::runtime_error);
    EXPECT_EQ(std::filesystem::file_size(file_), 1U);
}

}  // namespace
}  // namespace vw::nexus
