#include <VWStorage/Postgres/DatabaseAddress.hpp>

#include <gtest/gtest.h>
#include <unistd.h>

#include <cstdlib>
#include <fstream>
#include <stdexcept>

namespace vw::storage {
namespace {

namespace fs = std::filesystem;

class DatabaseAddressTest : public testing::Test {
protected:
    void SetUp() override {
        ::unsetenv("VW_DATABASE");
        ::unsetenv("VW_DATABASE_FILE");
        std::ofstream{file_} << "host=/run/postgresql dbname=land\n";
        fs::permissions(file_, fs::perms::owner_read | fs::perms::owner_write);
    }
    void TearDown() override {
        ::unsetenv("VW_DATABASE");
        ::unsetenv("VW_DATABASE_FILE");
        fs::remove(file_);
    }

    const fs::path file_ =
        fs::temp_directory_path() / ("vw_address_" + std::to_string(::getpid()));
};

TEST_F(DatabaseAddressTest, ComesFromTheEnvironmentOrAFile) {
    EXPECT_FALSE(DatabaseAddress::from_environment());
    ::setenv("VW_DATABASE", "dbname=one", 1);
    EXPECT_EQ(DatabaseAddress::from_environment()->secret_text(), "dbname=one");
    ::setenv("VW_DATABASE_FILE", file_.c_str(), 1);
    EXPECT_EQ(DatabaseAddress::from_environment()->secret_text(),
              "host=/run/postgresql dbname=land");
}

TEST_F(DatabaseAddressTest, AFileThatOthersCanReadIsRefused) {
    fs::permissions(file_, fs::perms::group_read, fs::perm_options::add);
    EXPECT_THROW(static_cast<void>(DatabaseAddress::from_file(file_)), std::runtime_error);
    EXPECT_THROW(static_cast<void>(DatabaseAddress::from_file("/nowhere")), std::runtime_error);
}

TEST_F(DatabaseAddressTest, AMistakeDoesNotShowThePassword) {
    try {
        const DatabaseAddress address{"password=hunter2 hunter3"};
        FAIL();
    } catch (const std::runtime_error& error) {
        EXPECT_EQ(std::string{error.what()}.find("hunter"), std::string::npos);
    }
    EXPECT_THROW(DatabaseAddress{""}, std::runtime_error);
}

}  // namespace
}  // namespace vw::storage
