#pragma once

#include <VWShared/Core/Bytes.hpp>

#include <flatbuffers/flatbuffers.h>

#include <cstdint>
#include <optional>
#include <type_traits>
#include <utility>

namespace vw::packets {

/// The verifier checks that a list is inside the bytes, but not that its elements are where
/// their type needs them. What was written honestly always is, and an empty list lies anywhere.
template <typename... Elements>
[[nodiscard]] bool are_aligned(const flatbuffers::Vector<Elements>*... lists) {
    return ((lists == nullptr || lists->empty() ||
             reinterpret_cast<std::uintptr_t>(lists->Data()) %
                     alignof(std::remove_pointer_t<Elements>) ==
                 0) &&
            ...);
}

/// A verified FlatBuffers table and the bytes it lives in.
///
/// The bytes are copied because a payload follows a one-byte packet id and is
/// therefore misaligned for FlatBuffers. Use it for reliable packets; packets
/// sent many times a second use a fixed struct.
template <typename Table>
class TablePayload {
public:
    [[nodiscard]] static std::optional<TablePayload> parse(ByteView payload) {
        TablePayload result{ByteBuffer{payload.begin(), payload.end()}};
        flatbuffers::Verifier verifier{result.data(), result.bytes_.size()};
        if (!verifier.VerifyBuffer<Table>(nullptr)) {
            return std::nullopt;
        }
        return result;
    }

    static void append(flatbuffers::FlatBufferBuilder& builder, flatbuffers::Offset<Table> root,
                       ByteBuffer& out) {
        builder.Finish(root);
        const auto* bytes = reinterpret_cast<const std::byte*>(builder.GetBufferPointer());
        out.insert(out.end(), bytes, bytes + builder.GetSize());
    }

    [[nodiscard]] const Table& table() const { return *flatbuffers::GetRoot<Table>(data()); }

private:
    explicit TablePayload(ByteBuffer bytes) : bytes_(std::move(bytes)) {}

    [[nodiscard]] const std::uint8_t* data() const {
        return reinterpret_cast<const std::uint8_t*>(bytes_.data());
    }

    ByteBuffer bytes_;
};

}  // namespace vw::packets
