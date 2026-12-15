#pragma once

#include <VWShared/Packets/Objects/VWScriptRequestPacket.hpp>
#include <VWShared/Packets/Objects/VWScriptStatePacket.hpp>
#include <VWShared/Packets/Objects/VWThingAnimPacket.hpp>

#include <cstdint>
#include <deque>
#include <optional>
#include <utility>

namespace vw::client {

/// Receives `VWScriptStatePacket` and `VWThingAnimPacket` snapshots from the server.
class KnownScripts {
public:
    void operator()(const packets::VWScriptStatePacket& packet) {
        if (arrived_.size() >= kMaxQueued) { arrived_.pop_front(); }
        arrived_.push_back(packet);
    }

    void operator()(const packets::VWThingAnimPacket& packet) {
        if (anims_.size() >= kMaxAnims) { anims_.pop_front(); }
        anims_.push_back(packet);
    }

    [[nodiscard]] packets::VWScriptRequestPacket request_for(const things::ScriptRequest& req) {
        return {++next_request_, req};
    }

    [[nodiscard]] std::optional<packets::VWScriptStatePacket> take_state() {
        if (arrived_.empty()) { return std::nullopt; }
        auto first = std::move(arrived_.front());
        arrived_.pop_front();
        return first;
    }

    [[nodiscard]] std::optional<packets::VWThingAnimPacket> take_anim() {
        if (anims_.empty()) { return std::nullopt; }
        auto first = std::move(anims_.front());
        anims_.pop_front();
        return first;
    }

private:
    static constexpr std::size_t kMaxQueued = 32;
    static constexpr std::size_t kMaxAnims = 128;

    std::uint32_t next_request_ = 0;
    std::deque<packets::VWScriptStatePacket> arrived_;
    std::deque<packets::VWThingAnimPacket> anims_;
};

}  // namespace vw::client
