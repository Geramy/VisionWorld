#include <VWScanCore/Model/PictureSize.hpp>

#include "TestThing.hpp"

#include <gtest/gtest.h>

namespace vw::scan {
namespace {

ByteBuffer jpeg() {
    // A part of 4 bytes to skip, then the head of the picture: 8 bits, 0x0102 high, 0x0304 wide.
    return bytes_of(std::string_view{"\xFF\xD8\xFF\xE0\0\x04JF\xFF\xC0\0\x11\x08\x01\x02\x03\x04", 17});
}

TEST(PictureSizeTest, ReadsBothKinds) {
    EXPECT_EQ(picture_size(png_head()), (PictureSize{0x40, 0x20}));
    EXPECT_EQ(picture_size(jpeg()), (PictureSize{0x0304, 0x0102}));
}

TEST(PictureSizeTest, RefusesShortenedHeads) {
    for (const ByteBuffer& whole : {png_head(), jpeg()}) {
        for (std::size_t length = 0; length < whole.size(); ++length) {
            EXPECT_FALSE(picture_size(ByteView{whole}.first(length))) << length;
        }
    }
    EXPECT_FALSE(picture_size(bytes_of("GIF89a and more than enough text")));
}

}  // namespace
}  // namespace vw::scan
