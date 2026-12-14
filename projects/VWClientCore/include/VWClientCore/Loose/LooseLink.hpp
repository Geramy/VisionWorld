#pragma once

#include <VWClientCore/Loose/LooseView.hpp>
#include <VWClientCore/Threads/LatestValue.hpp>
#include <VWClientCore/Threads/Mailbox.hpp>
#include <VWShared/Packets/Objects/VWLooseGripPacket.hpp>
#include <VWShared/Packets/Objects/VWLooseHandsPacket.hpp>

#include <optional>
#include <utility>
#include <vector>

namespace vw::client {

/// Carries what the player does with loose things to the network thread, and what the server
/// tells of them back. One thread grabs and lets go, the other sends and hears. It is the loose
/// counterpart of ThingsLink.
class LooseLink {
public:
    /// The drawing thread: takes a thing or lets it go, which is how things are thrown.
    void grab(const packets::VWLooseGripPacket& grip) {
        static_cast<void>(grabs_.post(std::optional{grip}));
    }
    /// The drawing thread: where the hands want what they hold.
    void hands(const packets::VWLooseHandsPacket& hands) {
        static_cast<void>(hands_.post(std::optional{hands}));
    }

    /// The drawing thread. Null when nothing new has come from the server.
    [[nodiscard]] const LooseView* take_view() {
        const auto* view = seen_.take();
        return view != nullptr && view->has_value() ? &**view : nullptr;
    }

    /// Network thread: a new visit begins. Grabs from before are too old.
    void begin_visit() {
        while (grabs_.take()) {
        }
        while (hands_.take()) {
        }
        seen_.publish(std::nullopt);
    }
    /// Network thread: passes on what came since the last call, both ways. `client` is the
    /// WorldClient of this visit.
    template <typename Client>
    void run(Client& client) {
        while (const auto grip = grabs_.take()) {
            client.tell(**grip);
        }
        while (const auto hands = hands_.take()) {
            client.tell(**hands);
        }
        seen_.publish(client.loose());
    }

private:
    Mailbox<std::optional<packets::VWLooseGripPacket>> grabs_;
    Mailbox<std::optional<packets::VWLooseHandsPacket>> hands_;
    LatestValue<std::optional<LooseView>> seen_;
};

}  // namespace vw::client
