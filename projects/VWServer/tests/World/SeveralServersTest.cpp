#include "TestHeadset.hpp"

#include <VWServer/World/WorldServer.hpp>

#include <chrono>
#include <cstdint>
#include <set>

namespace vw::server {
namespace {

using namespace std::chrono_literals;

/// One of several servers that run the same world, with two visitors.
class OneServer {
public:
    explicit OneServer(const WorldRules& rules) : world_(transport_, rules) {
        for (auto* const headset : {&first_, &second_}) {
            headset->send(packets::VWHelloPacket{kProtocolVersion, "Somebody"});
        }
    }

    void step(TimePoint now) {
        world_.step(now);
        first_.receive();
        second_.receive();
    }

    [[nodiscard]] std::uint32_t tick() const { return world_.tick(); }
    [[nodiscard]] std::set<PlayerId> players() const { return {first_.player, second_.player}; }

private:
    net::LoopbackNetwork network_;
    net::LoopbackTransport transport_ = network_.attach(kServer);
    WorldServer<net::LoopbackTransport> world_;
    TestHeadset first_{network_, PeerId{1}};
    TestHeadset second_{network_, PeerId{2}};
};

TEST(SeveralServersTest, GiveNobodyTheSameIdAndHaveTheSameTime) {
    constexpr std::uint16_t kLastNumber = 0xFFFF;
    const TimePoint began{5s};
    WorldRules rules;
    rules.began_at = began;
    OneServer main{rules};
    rules.server_number = 1;
    OneServer helper{rules};
    rules.server_number = kLastNumber;
    OneServer last{rules};

    // The helper starts an hour later, and is never asked at the same moment.
    main.step(began);
    auto now = began + 1h;
    for (auto i = 0; i < 20; ++i, now += 33ms) {
        main.step(now);
        helper.step(now + 7ms);
        last.step(now + 14ms);
        EXPECT_LE(helper.tick() - main.tick(), 1U);
        EXPECT_LE(last.tick() - main.tick(), 1U);
    }

    std::set<PlayerId> everybody;
    for (const auto* const server : {&main, &helper, &last}) {
        everybody.merge(server->players());
    }
    EXPECT_EQ(everybody.size(), 6U);
    EXPECT_FALSE(everybody.contains(PlayerId{})) << "that is nobody";
}

}  // namespace
}  // namespace vw::server
