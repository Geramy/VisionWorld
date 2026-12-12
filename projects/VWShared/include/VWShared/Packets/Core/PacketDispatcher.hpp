#pragma once

#include <VWShared/Packets/Core/DispatchResult.hpp>
#include <VWShared/Packets/Core/IVWPacket.hpp>

#include <array>
#include <concepts>
#include <cstddef>

namespace vw::packets {

/// Turns received frames into typed packets. Each side lists only the packets it
/// accepts, so a headset cannot make the server handle a server packet.
template <PacketType... Packets>
class PacketDispatcher {
public:
    /// Calls `handler(packet)` with the packet class the frame holds.
    template <typename Handler>
        requires(std::invocable<Handler&, const Packets&> && ...)
    static DispatchResult dispatch(Channel channel, ByteView frame, Handler&& handler) {
        if (frame.empty()) {
            return DispatchResult::Empty;
        }

        const auto id = static_cast<PacketId>(frame.front());
        const auto payload = frame.subspan(1);
        auto result = DispatchResult::Unknown;
        static_cast<void>(
            ((Packets::id() == id && (result = handle<Packets>(channel, payload, handler), true)) ||
             ...));
        return result;
    }

private:
    template <typename Packet, typename Handler>
    static DispatchResult handle(Channel channel, ByteView payload, Handler& handler) {
        if (channel != Packet::kChannel) {
            return DispatchResult::WrongChannel;
        }
        const auto packet = Packet::parse(payload);
        if (!packet) {
            return DispatchResult::Malformed;
        }
        handler(*packet);
        return DispatchResult::Handled;
    }

    static consteval bool ids_are_unique() {
        constexpr std::array ids{Packets::id()...};
        for (std::size_t i = 0; i < ids.size(); ++i) {
            for (std::size_t j = i + 1; j < ids.size(); ++j) {
                if (ids[i] == ids[j]) {
                    return false;
                }
            }
        }
        return true;
    }
    static_assert(sizeof...(Packets) > 0 && ids_are_unique(), "every packet needs its own id");
};

}  // namespace vw::packets
