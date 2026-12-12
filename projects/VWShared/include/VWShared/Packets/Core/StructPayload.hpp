#pragma once

#include <VWShared/Core/Bytes.hpp>

#include <cstring>
#include <optional>
#include <type_traits>

namespace vw::packets {

/// Reads and writes FlatBuffers structs, which have a fixed size and layout.
/// Bytes are copied, so the source needs no alignment.
template <typename Struct>
    requires std::is_trivially_copyable_v<Struct>
class StructPayload {
public:
    /// The struct at the front of `bytes`, or nullopt when they are too short.
    [[nodiscard]] static std::optional<Struct> read_front(ByteView bytes) {
        if (bytes.size() < sizeof(Struct)) {
            return std::nullopt;
        }
        Struct value;
        std::memcpy(&value, bytes.data(), sizeof(value));
        return value;
    }

    /// The struct when `bytes` hold it and nothing else.
    [[nodiscard]] static std::optional<Struct> read_exact(ByteView bytes) {
        return bytes.size() == sizeof(Struct) ? read_front(bytes) : std::nullopt;
    }

    static void append(const Struct& value, ByteBuffer& out) {
        const auto bytes = std::as_bytes(std::span{&value, 1});
        out.insert(out.end(), bytes.begin(), bytes.end());
    }
};

}  // namespace vw::packets
