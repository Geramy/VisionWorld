#pragma once

#include <VWClientCore/Scripting/ScriptLink.hpp>
#include <VWClientCore/World/WorldClient.hpp>
#include <VWShared/Packets/Objects/VWThingClickPacket.hpp>

namespace vw::client {

/// Network-thread driver for `ScriptLink`, forwarding IDE requests, part clicks, and animations.
class ScriptErrand {
public:
    explicit ScriptErrand(ScriptLink& link) : link_(link) {
        static_cast<void>(link_.take_wishes());
        static_cast<void>(link_.take_clicks());
    }

    template <typename Transport>
    void run(WorldClient<Transport>& client) {
        if (!client.is_joined()) { return; }
        for (const auto& wish : link_.take_wishes()) {
            static_cast<void>(client.ask(wish));
        }
        for (auto& click : link_.take_clicks()) {
            client.tell(packets::VWThingClickPacket{std::move(click)});
        }
        auto& known = client.known().scripts;
        while (const auto packet = known.take_state()) {
            link_.show(packet->state());
        }
        while (const auto packet = known.take_anim()) {
            link_.push_anim(packet->state());
        }
    }

private:
    ScriptLink& link_;
};

}  // namespace vw::client
