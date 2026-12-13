#pragma once

#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Packets/Core/FrameLimits.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>

namespace vw::net {

/// Cuts a stream of bytes into frames. Each frame follows its length, a
/// little-endian 32-bit number.
class FrameReader {
public:
    using Length = std::uint32_t;

    /// Adds `frame` to `stream` the way a FrameReader expects it.
    static void append(ByteView frame, ByteBuffer& stream);

    /// Longer frames break the stream.
    void allow(std::size_t longest) { longest_ = longest; }

    void push(ByteView bytes);

    /// The next complete frame, if there is one.
    [[nodiscard]] std::optional<ByteBuffer> next();

    /// True after a length no honest sender writes. The rest of the stream is
    /// then meaningless.
    [[nodiscard]] bool is_broken() const { return is_broken_; }

private:
    ByteBuffer waiting_;
    /// How much of `waiting_` has been handed out.
    std::size_t taken_ = 0;
    std::size_t longest_ = packets::kMaxReliableFrameBytes;
    bool is_broken_ = false;
};

}  // namespace vw::net
