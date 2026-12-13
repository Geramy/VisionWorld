#include <VWBucket/Http/BucketSettings.hpp>

#include <gtest/gtest.h>

#include <fstream>
#include <stdexcept>

namespace vw::bucket {
namespace {

namespace fs = std::filesystem;

class BucketSettingsTest : public testing::Test {
protected:
    ~BucketSettingsTest() override { fs::remove(file_); }

    void write(const std::string& text, fs::perms rights = fs::perms::owner_read) {
        fs::remove(file_);
        std::ofstream{file_} << text;
        fs::permissions(file_, rights);
    }

    const fs::path file_ = fs::temp_directory_path() /
                           ("vw_bucket_" + std::string{testing::UnitTest::GetInstance()->current_test_info()->name()});
};

TEST_F(BucketSettingsTest, ReadsAllLines) {
    write("address=http://127.0.0.1:3900\nregion=here\nbucket=things\nkey=me\nsecret=a=b/c\n");
    const auto settings = BucketSettings::from_file(file_);
    EXPECT_EQ(settings.address, "http://127.0.0.1:3900");
    EXPECT_EQ(settings.region, "here");
    EXPECT_EQ(settings.bucket, "things");
    EXPECT_EQ(settings.keys.id, "me");
    EXPECT_EQ(settings.keys.secret, "a=b/c");
}

TEST_F(BucketSettingsTest, RefusesWhatIsMissingOrOpenToOthers) {
    write("address=http://127.0.0.1\nregion=here\nbucket=things\nkey=me\n");
    EXPECT_THROW(static_cast<void>(BucketSettings::from_file(file_)), std::runtime_error);
    write("address=127.0.0.1\nregion=here\nbucket=things\nkey=me\nsecret=x\n");
    EXPECT_THROW(static_cast<void>(BucketSettings::from_file(file_)), std::runtime_error);
    write("address=http://127.0.0.1\nregion=here\nbucket=things\nkey=me\nsecret=x\n",
          fs::perms::owner_read | fs::perms::others_read);
    EXPECT_THROW(static_cast<void>(BucketSettings::from_file(file_)), std::runtime_error);
}

}  // namespace
}  // namespace vw::bucket
