#pragma once

#include <VWShared/Packets/Objects/VWScriptRequestPacket.hpp>
#include <VWShared/Packets/Objects/VWScriptStatePacket.hpp>

#include <cstdint>
#include <deque>
#include <optional>
#include <utility>

namespace vw::client {

/// Receives `VWScriptStatePacket` snapshots from the server and numbers outgoing script requests.
class KnownScripts {
public:
    void operator()(const packets::VWScriptStatePacket& packet) {
        if (arrived_.size() >= kMaxQueued) { arrived_.pop_front(); }
        arrived_.push_back(packet);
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

private:
    static constexpr std::size_t kMaxQueued = 32;

    std::uint32_t next_request_ = 0;
    std::deque<packets::VWScriptStatePacket> arrived_;
};

}  // namespace vw::client
