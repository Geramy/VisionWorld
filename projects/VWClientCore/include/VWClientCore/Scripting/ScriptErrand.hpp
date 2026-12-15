#pragma once

#include <VWClientCore/Scripting/ScriptLink.hpp>
#include <VWClientCore/World/WorldClient.hpp>

namespace vw::client {

/// Network-thread driver for `ScriptLink`, forwarding IDE requests and publishing server states.
class ScriptErrand {
public:
    explicit ScriptErrand(ScriptLink& link) : link_(link) {
        static_cast<void>(link_.take_wishes());
    }

    template <typename Transport>
    void run(WorldClient<Transport>& client) {
        if (!client.is_joined()) { return; }
        for (const auto& wish : link_.take_wishes()) {
            static_cast<void>(client.ask(wish));
        }
        auto& known = client.known().scripts;
        while (const auto packet = known.take_state()) {
            link_.show(packet->state());
        }
    }

private:
    ScriptLink& link_;
};

}  // namespace vw::client
