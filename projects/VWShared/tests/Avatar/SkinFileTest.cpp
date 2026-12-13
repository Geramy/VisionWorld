#include <VWShared/Avatar/SkinFile.hpp>

#include <gtest/gtest.h>

namespace vw::avatar {
namespace {

Sha256::Digest name_of(std::uint8_t first) {
    Sha256::Digest name{};
    name.front() = first;
    return name;
}

SkinFile usual() {
    return {.face = name_of(1), .head = name_of(2), .body = name_of(3), .fine_face = {}, .fine_body = {}};
}

SkinFile fine() {
    auto file = usual();
    file.fine_face = name_of(4);
    file.fine_body = name_of(5);
    return file;
}

TEST(SkinFileTest, ArrivesAsItWas) {
    EXPECT_EQ(SkinFile::from_bytes(usual().to_bytes()), usual());
    EXPECT_EQ(SkinFile::from_bytes(fine().to_bytes()), fine());
}

TEST(SkinFileTest, IsAlwaysAsLong) {
    EXPECT_EQ(usual().to_bytes().size(), SkinFile::kBytes);
    EXPECT_EQ(fine().to_bytes().size(), SkinFile::kBytes);
}

TEST(SkinFileTest, NamesAllItsPictures) {
    EXPECT_EQ(usual().pages(), (std::vector{name_of(1), name_of(2), name_of(3)}));
    EXPECT_EQ(fine().pages().size(), 5U);
}

TEST(SkinFileTest, SaysWhichLayoutItFollows) {
    auto later = usual();
    EXPECT_EQ(SkinFile::from_bytes(later.to_bytes())->layout, SkinFile::kLayout);
    later.layout = SkinFile::kLayout + 1;
    EXPECT_EQ(SkinFile::from_bytes(later.to_bytes()), later);
}

TEST(SkinFileTest, OtherFilesAreNone) {
    EXPECT_FALSE(SkinFile::from_bytes({}));
    auto bytes = fine().to_bytes();
    bytes.resize(bytes.size() / 2);
    EXPECT_FALSE(SkinFile::from_bytes(bytes));
    auto half = usual();
    half.fine_face = name_of(4);
    EXPECT_FALSE(SkinFile::from_bytes(half.to_bytes()));
}

}  // namespace
}  // namespace vw::avatar
