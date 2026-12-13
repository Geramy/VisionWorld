#pragma once

#include "../Ownership/TrustingTransport.hpp"

#include <VWClientCore/World/WorldClient.hpp>
#include <VWServer/World/WorldServer.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>

namespace vw::bot {

/// Ann and Bob in a real world in one process, on a clock the test controls.
class StoryWorld : public testing::Test {
protected:
    using Transport = TrustingTransport<net::LoopbackTransport>;
    using Client = client::WorldClient<Transport>;

    static constexpr PeerId kServer{1000};

    void SetUp() override { start(); }

    /// The world begins again with what the store kept, and both come back.
    void start() {
        open_doors();
        ASSERT_TRUE(ann_->client.is_joined());
        ASSERT_TRUE(bob_->client.is_joined());
    }
    /// The same when not everyone may come in.
    void open_doors() {
        bob_.reset();
        ann_.reset();
        world_.reset();
        network_ = {};
        server_ = std::make_unique<Transport>(network_.attach(kServer));
        world_ = std::make_unique<World>(*server_, rules_, store_, mail_, inventories_);
        ann_ = std::make_unique<Player>(network_.attach(PeerId{1}), std::uint8_t{1}, "Ann");
        bob_ = std::make_unique<Player>(network_.attach(PeerId{2}), std::uint8_t{2}, "Bob");
        for (int i = 0; i < 30; ++i) {
            pass();
        }
    }

    std::chrono::milliseconds pass() {
        constexpr std::chrono::milliseconds kStep{33};
        EXPECT_TRUE(world_->finish(std::chrono::seconds{10}));
        world_->land().generator().finish();
        now_ += kStep;
        world_->step(now_);
        ann_->client.receive(now_);
        bob_->client.receive(now_);
        return kStep;
    }

    [[nodiscard]] Client& ann() { return ann_->client; }
    [[nodiscard]] Client& bob() { return bob_->client; }

    server::WorldRules rules_;
    std::shared_ptr<land::MemoryMailStore> mail_ = std::make_shared<land::MemoryMailStore>();

private:
    struct Player {
        Player(net::LoopbackTransport own, std::uint8_t person, const std::string& name)
            : transport(std::move(own), person), client(transport, kServer) {
            client.join(name);
        }

        Transport transport;
        Client client;
    };
    using World = server::WorldServer<Transport>;

    net::LoopbackNetwork network_;
    std::shared_ptr<land::MemoryLandStore> store_ = std::make_shared<land::MemoryLandStore>();
    std::shared_ptr<inventory::MemoryInventoryStore> inventories_ =
        std::make_shared<inventory::MemoryInventoryStore>();
    std::unique_ptr<Transport> server_;
    std::unique_ptr<World> world_;
    std::unique_ptr<Player> ann_;
    std::unique_ptr<Player> bob_;
    TimePoint now_{std::chrono::hours{1}};
};

}  // namespace vw::bot
