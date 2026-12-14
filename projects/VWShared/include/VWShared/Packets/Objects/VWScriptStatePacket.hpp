#pragma once

#include <VWShared/Packets/Core/IVWTcpPacket.hpp>
#include <VWShared/Things/ThingScript.hpp>

#include <cstdint>

namespace vw::packets {

/// Server snapshot of a placed object's Luau script, diagnostics, console output, resource usage,
/// and AI helper reply/draft.
class VWScriptStatePacket : public IVWTcpPacket<VWScriptStatePacket> {
public:
    static constexpr PacketId kId = PacketId::ScriptState;

    VWScriptStatePacket(std::uint32_t request, things::ScriptState state)
        : request_(request), state_(std::move(state)) {}

    [[nodiscard]] std::uint32_t request() const { return request_; }
    [[nodiscard]] const things::ScriptState& state() const { return state_; }

private:
    friend class IVWPacket<VWScriptStatePacket>;

    [[nodiscard]] static std::optional<VWScriptStatePacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t request_;
    things::ScriptState state_;
};

}  // namespace vw::packets
