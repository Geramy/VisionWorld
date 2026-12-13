#pragma once

#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Core/TickClock.hpp>
#include <VWShared/Packets/Voice/VWVoicePacket.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

namespace vw::voice {

/// A voice packet as it waits to be played. It has a fixed size, so that the thread that
/// plays sound never takes or frees memory.
struct ReceivedStep {
    std::uint16_t step = 0;
    /// Another number for each person and each time they switch the microphone on.
    std::uint32_t stream = 0;
    bool begins = false;
    TimePoint arrived_at{};
    std::uint16_t size = 0;
    std::array<std::byte, packets::VWVoicePacket::kMaxSoundBytes> bytes{};

    ReceivedStep() = default;
    /// `person` is another number for each person whose packets go the same way.
    ReceivedStep(const packets::VWVoicePacket& packet, TimePoint now, std::uint32_t person = 0)
        : step(packet.frame().step()),
          stream(person << 8U | packet.frame().stream()),
          begins(packet.frame().begins() != 0),
          arrived_at(now),
          size(static_cast<std::uint16_t>(packet.sound().size())) {
        std::ranges::copy(packet.sound(), bytes.begin());
    }

    [[nodiscard]] ByteView sound() const { return ByteView{bytes}.first(size); }
};

}  // namespace vw::voice
