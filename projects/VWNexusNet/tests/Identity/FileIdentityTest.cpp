#include "FileOfTest.hpp"

#include <VWNexusNet/Identity/FileIdentity.hpp>

#include <gtest/gtest.h>

#include <fstream>

namespace vw::nexus {
namespace {

class FileIdentityTest : public ::testing::Test {
protected:
    FileIdentityTest() { std::filesystem::remove(file_); }

    static constexpr auto kOnlyItsUser =
        std::filesystem::perms::owner_read | std::filesystem::perms::owner_write;

    std::filesystem::path file_ = test::FileOfTest::named("identity.json");
};

TEST_F(FileIdentityTest, KeepsTheSameIdentityWhereOnlyItsUserCanReadIt) {
    const auto made = FileIdentity::load_or_create(file_);
    EXPECT_TRUE(made.is_valid());
    EXPECT_EQ(FileIdentity::load_or_create(file_).public_key(), made.public_key());
    EXPECT_EQ(std::filesystem::status(file_).permissions(),
              kOnlyItsUser);
}

TEST_F(FileIdentityTest, RefusesOneThatOthersCanRead) {
    static_cast<void>(FileIdentity::load_or_create(file_));
    for (const auto other : {std::filesystem::perms::group_read, std::filesystem::perms::others_read}) {
        std::filesystem::permissions(file_, kOnlyItsUser | other);
        EXPECT_THROW(static_cast<void>(FileIdentity::load_or_create(file_)), std::runtime_error);
    }
}

TEST_F(FileIdentityTest, DoesNotReplaceADamagedOne) {
    std::ofstream{file_} << "{";
    std::filesystem::permissions(file_, kOnlyItsUser);
    EXPECT_THROW(static_cast<void>(FileIdentity::load_or_create(file_)), std::runtime_error);
    EXPECT_EQ(std::filesystem::file_size(file_), 1U);
}

}  // namespace
}  // namespace vw::nexus
