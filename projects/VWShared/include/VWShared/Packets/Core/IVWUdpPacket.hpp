#pragma once

#include <VWShared/Packets/Core/IVWPacket.hpp>

namespace vw::packets {

/// A packet where only the latest matters, such as movement or voice.
template <typename Derived>
class IVWUdpPacket : public IVWPacket<Derived> {
public:
    static constexpr Channel kChannel = Channel::Unreliable;

protected:
    IVWUdpPacket() = default;
    ~IVWUdpPacket() = default;
    IVWUdpPacket(const IVWUdpPacket&) = default;
    IVWUdpPacket& operator=(const IVWUdpPacket&) = default;
};

}  // namespace vw::packets
