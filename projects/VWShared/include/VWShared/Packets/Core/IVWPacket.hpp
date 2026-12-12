#pragma once

#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Packets/Core/Channel.hpp>
#include <VWShared/Packets/Core/PacketId.hpp>

#include <concepts>
#include <optional>

namespace vw::packets {

/// CRTP base of every packet. Derived provides:
///   static constexpr PacketId kId;
///   static std::optional<Derived> do_parse(ByteView payload);
///   void do_write(ByteBuffer& out) const;
///
/// do_parse receives untrusted bytes. It returns a packet only when the bytes
/// are well formed and every value is in range.
template <typename Derived>
class IVWPacket {
public:
    [[nodiscard]] static constexpr PacketId id() { return Derived::kId; }

    [[nodiscard]] static std::optional<Derived> parse(ByteView payload) {
        return Derived::do_parse(payload);
    }

    /// The bytes to send: the packet id, then the payload.
    [[nodiscard]] ByteBuffer to_frame() const {
        ByteBuffer frame{static_cast<std::byte>(id())};
        self().do_write(frame);
        return frame;
    }

protected:
    IVWPacket() = default;
    ~IVWPacket() = default;
    IVWPacket(const IVWPacket&) = default;
    IVWPacket& operator=(const IVWPacket&) = default;

private:
    [[nodiscard]] const Derived& self() const { return static_cast<const Derived&>(*this); }
};

template <typename T>
concept PacketType = std::derived_from<T, IVWPacket<T>> && requires {
    { T::id() } -> std::same_as<PacketId>;
    { T::kChannel } -> std::convertible_to<Channel>;
};

}  // namespace vw::packets
