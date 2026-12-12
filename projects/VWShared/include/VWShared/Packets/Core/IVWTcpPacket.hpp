#pragma once

#include <VWShared/Packets/Core/IVWPacket.hpp>

namespace vw::packets {

/// A packet that must arrive, in order, such as a land edit or a mute.
template <typename Derived>
class IVWTcpPacket : public IVWPacket<Derived> {
public:
    static constexpr Channel kChannel = Channel::Reliable;

protected:
    IVWTcpPacket() = default;
    ~IVWTcpPacket() = default;
    IVWTcpPacket(const IVWTcpPacket&) = default;
    IVWTcpPacket& operator=(const IVWTcpPacket&) = default;
};

}  // namespace vw::packets
