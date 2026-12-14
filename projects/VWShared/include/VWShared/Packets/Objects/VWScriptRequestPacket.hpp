#pragma once

#include <VWShared/Packets/Core/IVWTcpPacket.hpp>
#include <VWShared/Things/ThingScript.hpp>

#include <cstdint>

namespace vw::packets {

/// Client request to load, check, save/run, stop, undo, or ask the server's AI helper about a
/// placed object's Luau script.
class VWScriptRequestPacket : public IVWTcpPacket<VWScriptRequestPacket> {
public:
    static constexpr PacketId kId = PacketId::ScriptRequest;

    VWScriptRequestPacket(std::uint32_t request, things::ScriptRequest body)
        : request_(request), body_(std::move(body)) {}

    [[nodiscard]] std::uint32_t request() const { return request_; }
    [[nodiscard]] const things::ScriptRequest& body() const { return body_; }

private:
    friend class IVWPacket<VWScriptRequestPacket>;

    [[nodiscard]] static std::optional<VWScriptRequestPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t request_;
    things::ScriptRequest body_;
};

}  // namespace vw::packets
