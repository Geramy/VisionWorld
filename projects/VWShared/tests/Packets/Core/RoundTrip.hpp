#pragma once

#include <VWShared/Core/Bytes.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>

namespace vw::packets {

/// What the other side gets.
template <typename Packet>
std::optional<Packet> round_trip(const Packet& packet) {
    const auto frame = packet.to_frame();
    return Packet::parse(ByteView{frame}.subspan(1));
}

/// Cuts and changes the bytes of a packet. Anything may come of it but harm.
template <typename Packet>
void expect_harmless(const Packet& packet) {
    const auto frame = packet.to_frame();
    const auto payload = ByteView{frame}.subspan(1);
    for (std::size_t size = 0; size < payload.size(); size += 1 + payload.size() / 200) {
        static_cast<void>(Packet::parse(payload.first(size)));
    }
    EXPECT_FALSE(Packet::parse(payload.first(payload.size() / 2)));
    for (std::size_t i = 0; i < payload.size(); i += 1 + payload.size() / 400) {
        for (const auto change : {0x01, 0x80, 0xFF}) {
            ByteBuffer broken{payload.begin(), payload.end()};
            broken[i] ^= std::byte(change);
            if (const auto parsed = Packet::parse(broken)) {
                static_cast<void>(parsed->to_frame());
            }
        }
    }
}

}  // namespace vw::packets
