#include <VWShared/Net/FrameReader.hpp>

#include <VWShared/Packets/Core/FrameLimits.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

namespace vw::net {
namespace {

ByteBuffer bytes(std::size_t count, int value) {
    return ByteBuffer(count, static_cast<std::byte>(value));
}

TEST(FrameReaderTest, FindsFramesHoweverTheStreamIsCut) {
    const std::vector frames{bytes(1, 1), bytes(300, 2), bytes(packets::kMaxReliableFrameBytes, 3),
                             bytes(2, 4)};
    ByteBuffer stream;
    for (const auto& frame : frames) {
        FrameReader::append(frame, stream);
    }

    for (const std::size_t piece : std::vector<std::size_t>{1, 3, 4'096, stream.size()}) {
        FrameReader reader;
        std::vector<ByteBuffer> found;
        for (auto rest = ByteView{stream}; !rest.empty();) {
            const auto size = std::min(piece, rest.size());
            reader.push(rest.first(size));
            rest = rest.subspan(size);
            while (auto frame = reader.next()) {
                found.push_back(std::move(*frame));
            }
        }
        EXPECT_EQ(found, frames) << "cut into pieces of " << piece;
        EXPECT_FALSE(reader.is_broken());
    }
}

TEST(FrameReaderTest, WritesTheLengthLittleEndian) {
    ByteBuffer stream;
    FrameReader::append(bytes(0x0102, 9), stream);
    EXPECT_EQ((ByteBuffer{stream.begin(), stream.begin() + 4}),
              (ByteBuffer{std::byte{2}, std::byte{1}, std::byte{0}, std::byte{0}}));
}

TEST(FrameReaderTest, BreaksOnALengthNobodyMaySend) {
    ByteBuffer empty;
    FrameReader::append({}, empty);
    ByteBuffer too_long;
    FrameReader::append(bytes(packets::kMaxReliableFrameBytes + 1, 5), too_long);

    for (const auto& stream : {empty, too_long, bytes(4, 0xFF)}) {
        FrameReader reader;
        reader.push(stream);
        EXPECT_FALSE(reader.next());
        EXPECT_TRUE(reader.is_broken());

        ByteBuffer good;
        FrameReader::append(bytes(1, 1), good);
        reader.push(good);
        EXPECT_FALSE(reader.next());
    }
}

TEST(FrameReaderTest, TakesOnlyShortFramesFromStrangers) {
    ByteBuffer stream;
    FrameReader::append(bytes(8, 1), stream);
    FrameReader::append(bytes(9, 1), stream);
    FrameReader reader;
    reader.allow(8);
    reader.push(stream);
    EXPECT_TRUE(reader.next());
    EXPECT_FALSE(reader.next());
    EXPECT_TRUE(reader.is_broken());
}

}  // namespace
}  // namespace vw::net
