#pragma once

#include "TestHeadset.hpp"

#include <VWServer/World/WorldServer.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>

namespace vw::server {

/// Ada, Grace and a world, on a clock that the test controls.
class TwoInAWorld : public testing::Test {
protected:
    explicit TwoInAWorld(const WorldRules& rules = {}) : rules_(rules) {}

    void step(Duration after = std::chrono::milliseconds{33}) {
        now_ += after;
        world_.step(now_);
        ada_.receive();
        grace_.receive();
    }

    /// Waits, as the steps here take no time.
    void work_out_land(const wire::WorldPosition& place) {
        world_.land().generator().wait_for(place);
    }

    void join_both() {
        ada_.send(packets::VWHelloPacket{kProtocolVersion, "Ada"});
        grace_.send(packets::VWHelloPacket{kProtocolVersion, "Grace"});
        wait_for_news();
    }

    void wait_for_news() {
        for (auto i = 0U; i < PresenceNews::kStepsBetweenTurns; ++i) {
            step();
        }
    }

    packets::VWMovePacket move(std::uint32_t sequence, float metres) {
        return packets::VWMovePacket{{sequence, 0, moved_by(rules_.spawn, {metres, 0, 0}), {}, 0}};
    }

    net::LoopbackNetwork network_;
    net::LoopbackTransport transport_ = network_.attach(kServer);
    WorldRules rules_;
    WorldServer<net::LoopbackTransport> world_{transport_, rules_};
    TestHeadset ada_{network_, PeerId{1}};
    TestHeadset grace_{network_, PeerId{2}};
    TimePoint now_{};
};

}  // namespace vw::server
