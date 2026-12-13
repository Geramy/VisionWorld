#pragma once

#include <VWPairing/Crypto/Join.hpp>
#include <VWPairing/Exchange/PairKeys.hpp>
#include <VWPairing/Exchange/Transcript.hpp>

#include <cstdint>
#include <optional>

namespace vw::pairing {

/// What a device keeps about another that it is paired with. No name of a person is in it.
struct Pair {
    PairKeys keys;
    DeviceKind other = DeviceKind::Phone;
    /// Seconds since 1970.
    std::uint64_t paired_at = 0;

    static constexpr std::uint8_t kVersion = 1;
    static constexpr std::size_t kBytes = 2 + 8 + 2 * 32;

    /// Without the name, under which it is kept.
    [[nodiscard]] Bytes to_bytes() const {
        std::array<std::uint8_t, 10> head{kVersion, static_cast<std::uint8_t>(other)};
        for (std::size_t i = 0; i < 8; ++i) {
            head[2 + i] = static_cast<std::uint8_t>(paired_at >> (8 * i));
        }
        return join(head, keys.session, keys.hint);
    }

    /// Empty for anything that this version did not write.
    [[nodiscard]] static std::optional<Pair> from_bytes(const Bytes32& name, View bytes) {
        if (bytes.size() != kBytes || bytes[0] != kVersion) {
            return std::nullopt;
        }
        Pair pair{.keys = {.session = bytes_at(bytes, 10), .hint = bytes_at(bytes, 42), .name = name},
                  .other = static_cast<DeviceKind>(bytes[1]),
                  .paired_at = 0};
        for (std::size_t i = 0; i < 8; ++i) {
            pair.paired_at |= std::uint64_t{bytes[2 + i]} << (8 * i);
        }
        return pair;
    }

    [[nodiscard]] bool operator==(const Pair&) const = default;
};

}  // namespace vw::pairing
