#include <VWBucket/Http/ListReader.hpp>

#include <VWFiles/Bucket/BucketTrouble.hpp>

#include <gtest/gtest.h>

#include <string>

namespace vw::bucket {
namespace {

using namespace std::chrono_literals;

std::string list_with(const std::string& entries) {
    return R"(<?xml version="1.0"?><ListBucketResult xmlns="x"><Name>b</Name><Prefix>files/</Prefix>)" +
           entries + "</ListBucketResult>";
}

TEST(ListReaderTest, ReadsNamesSizesAndTimes) {
    const auto entries = ListReader::read(
        list_with("<Contents><Key>files/aa</Key><LastModified>1970-01-02T00:00:01.000Z</LastModified>"
                  "<ETag>&quot;x&quot;</ETag><Size>12</Size></Contents><Contents><Size>0</Size>"
                  "<LastModified>1970-01-01T00:00:00Z</LastModified><Key>files/bb</Key></Contents>"));
    ASSERT_EQ(entries.size(), 2U);
    EXPECT_EQ(entries[0].name, "files/aa");
    EXPECT_EQ(entries[0].size, 12U);
    EXPECT_EQ(entries[0].changed_at.time_since_epoch(), 24h + 1s);
    EXPECT_EQ(entries[1].name, "files/bb");
}

TEST(ListReaderTest, AnEmptyBucketIsAList) { EXPECT_TRUE(ListReader::read(list_with("")).empty()); }

TEST(ListReaderTest, RefusesWhatIsNoList) {
    EXPECT_THROW(static_cast<void>(ListReader::read("<html>")), files::BucketTrouble);
    EXPECT_THROW(static_cast<void>(ListReader::read(list_with("<Contents><Key>a</Key></Contents>"))),
                 files::BucketTrouble);
    EXPECT_THROW(static_cast<void>(ListReader::read(list_with(
                     "<Contents><Key>a</Key><Size>-1</Size>"
                     "<LastModified>1970-01-01T00:00:00Z</LastModified></Contents>"))),
                 files::BucketTrouble);
}

TEST(ListReaderTest, KnowsWhatIsNoTime) {
    for (const auto* text : {"", "yesterday", "1970-13-01T00:00:00Z", "1970-01-01T00:00:00"}) {
        EXPECT_FALSE(ListReader::time(text)) << text;
    }
}

}  // namespace
}  // namespace vw::bucket
