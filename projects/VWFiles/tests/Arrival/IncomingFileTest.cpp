#include <VWFiles/Arrival/IncomingFile.hpp>

#include <gtest/gtest.h>

namespace vw::files {
namespace {

const ByteBuffer kFile(1000, std::byte{7});

TEST(IncomingFileTest, PutsThePiecesTogether) {
    IncomingFile file{Sha256::of(kFile), 1000};
    EXPECT_TRUE(file.add(0, ByteView{kFile}.first(600)));
    EXPECT_FALSE(file.is_complete());
    EXPECT_TRUE(file.add(600, ByteView{kFile}.subspan(600)));
    EXPECT_TRUE(file.is_complete());
    EXPECT_EQ(std::move(file).take(), kFile);
}

TEST(IncomingFileTest, RefusesWhatWasNotPromised) {
    IncomingFile file{Sha256::of(kFile), 500};
    EXPECT_FALSE(file.add(1, ByteView{kFile}.first(10)));
    EXPECT_FALSE(file.add(0, ByteView{kFile}.first(501)));
    EXPECT_FALSE(file.add(0, {}));
    EXPECT_TRUE(file.add(0, ByteView{kFile}.first(500)));
    EXPECT_FALSE(file.add(500, ByteView{kFile}.first(1)));
    EXPECT_FALSE(std::move(file).take());
}

}  // namespace
}  // namespace vw::files
